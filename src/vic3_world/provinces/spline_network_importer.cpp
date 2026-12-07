#include "src/vic3_world/provinces/spline_network_importer.h"

#include <external/commonItems/Log.h>
#include <external/fmt/include/fmt/format.h>
#include <external/stb/stb_image.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <stdexcept>



using std::filesystem::path;



namespace
{

// spline_network.splnet is in Paradox's binary format: little-endian 16-bit tokens, some followed by a value.
constexpr uint16_t kEqualsToken = 0x0001;
constexpr uint16_t kOpenToken = 0x0003;
constexpr uint16_t kCloseToken = 0x0004;
constexpr uint16_t kIntToken = 0x000C;
constexpr uint16_t kFloatToken = 0x000D;
constexpr uint16_t kBoolToken = 0x000E;
constexpr uint16_t kStringToken = 0x000F;
constexpr uint16_t kUintToken = 0x0014;
constexpr uint16_t kQuotedStringToken = 0x0017;
constexpr uint16_t kFixedPointToken = 0x0167;
constexpr uint16_t kUint64Token = 0x029C;
constexpr uint16_t kInt64Token = 0x0317;

// The game does not ship the names of these keys; they are identified by their use in the file.
constexpr uint16_t kIdKey = 0x000B;
constexpr uint16_t kPositionKey = 0x004C;
constexpr uint16_t kPointsKey = 0x05F4;
constexpr uint16_t kPathsKey = 0x05F5;
constexpr uint16_t kPathPointsKey = 0x05F7;


struct Node
{
   uint16_t key = 0;
   std::vector<double> values;
   std::vector<Node> children;
};


class BinaryReader
{
  public:
   explicit BinaryReader(std::vector<char> data): data_(std::move(data)) {}

   [[nodiscard]] bool AtEnd() const { return position_ >= data_.size(); }

   [[nodiscard]] std::optional<uint16_t> PeekToken() const
   {
      if (position_ + sizeof(uint16_t) > data_.size())
      {
         return std::nullopt;
      }
      return Read<uint16_t>(position_);
   }

   uint16_t ReadToken()
   {
      const auto token = Read<uint16_t>(position_);
      position_ += sizeof(uint16_t);
      return token;
   }

   // Reads the value that follows a value token. Returns nullopt if the token is not a value token.
   std::optional<double> ReadValue(uint16_t token)
   {
      switch (token)
      {
         case kIntToken:
            return Advance<int32_t>();
         case kUintToken:
            return Advance<uint32_t>();
         case kFloatToken:
            return Advance<float>();
         case kBoolToken:
            return Advance<uint8_t>();
         case kFixedPointToken:
            return static_cast<double>(Advance<int64_t>()) / 100000.0;
         case kUint64Token:
            return static_cast<double>(Advance<uint64_t>());
         case kInt64Token:
            return static_cast<double>(Advance<int64_t>());
         case kStringToken:
         case kQuotedStringToken:
         {
            const auto length = Advance<uint16_t>();
            position_ += length;
            return 0.0;
         }
         default:
            return std::nullopt;
      }
   }

  private:
   template <typename T>
   [[nodiscard]] T Read(size_t position) const
   {
      if (position + sizeof(T) > data_.size())
      {
         throw std::runtime_error("Unexpected end of spline network.");
      }
      std::array<char, sizeof(T)> bytes{};
      std::copy_n(data_.begin() + static_cast<std::ptrdiff_t>(position), sizeof(T), bytes.begin());
      return std::bit_cast<T>(bytes);
   }

   template <typename T>
   T Advance()
   {
      const T value = Read<T>(position_);
      position_ += sizeof(T);
      return value;
   }

   std::vector<char> data_;
   size_t position_ = 0;
};


// Parses the whole file into a tree of nodes.
Node ParseNetwork(BinaryReader& reader)
{
   Node root;

   // the blocks that are open, innermost last. A node only gains children while it is innermost, so these pointers
   // stay valid.
   std::vector<Node*> open_nodes{&root};
   while (!reader.AtEnd())
   {
      Node& node = *open_nodes.back();

      const uint16_t token = reader.ReadToken();
      if (token == kCloseToken)
      {
         if (open_nodes.size() == 1)
         {
            break;
         }
         open_nodes.pop_back();
         continue;
      }
      if (token == kOpenToken)
      {
         open_nodes.push_back(&node.children.emplace_back());
         continue;
      }
      if (const std::optional<double> value = reader.ReadValue(token); value)
      {
         node.values.push_back(*value);
         continue;
      }

      Node& child = node.children.emplace_back(Node{.key = token});
      if (reader.PeekToken() == kEqualsToken)
      {
         reader.ReadToken();
         const uint16_t value_token = reader.ReadToken();
         if (value_token == kOpenToken)
         {
            open_nodes.push_back(&child);
         }
         else if (const std::optional<double> value = reader.ReadValue(value_token); value)
         {
            child.values.push_back(*value);
         }
      }
   }

   return root;
}


const Node* FindChild(const Node& node, uint16_t key)
{
   const auto itr = std::ranges::find_if(node.children, [key](const Node& child) {
      return child.key == key;
   });
   if (itr == node.children.end())
   {
      return nullptr;
   }
   return &*itr;
}


struct Point
{
   double x = 0.0;
   double y = 0.0;
};


std::map<uint64_t, Point> GetPoints(const Node& root)
{
   std::map<uint64_t, Point> points;

   const Node* points_node = FindChild(root, kPointsKey);
   if (points_node == nullptr)
   {
      return points;
   }

   for (const Node& point_node: points_node->children)
   {
      const Node* id = FindChild(point_node, kIdKey);
      const Node* position = FindChild(point_node, kPositionKey);
      if (id == nullptr || id->values.empty() || position == nullptr || position->values.size() < 2)
      {
         continue;
      }
      points.emplace(static_cast<uint64_t>(id->values[0]), Point{.x = position->values[0], .y = position->values[1]});
   }

   return points;
}


std::vector<std::vector<Point>> GetPaths(const Node& root, const std::map<uint64_t, Point>& points)
{
   std::vector<std::vector<Point>> paths;

   const Node* paths_node = FindChild(root, kPathsKey);
   if (paths_node == nullptr)
   {
      return paths;
   }

   for (const Node& path_node: paths_node->children)
   {
      const Node* path_points = FindChild(path_node, kPathPointsKey);
      if (path_points == nullptr)
      {
         continue;
      }

      std::vector<Point> path;
      for (const double point_id: path_points->values)
      {
         if (const auto itr = points.find(static_cast<uint64_t>(point_id)); itr != points.end())
         {
            path.push_back(itr->second);
         }
      }
      paths.push_back(path);
   }

   return paths;
}


class ProvinceImage
{
  public:
   explicit ProvinceImage(const path& image_path)
   {
      data_ = stbi_load(image_path.string().c_str(), &width_, &height_, &depth_, 0);
      if (data_ == nullptr)
      {
         throw std::runtime_error(fmt::format("Could not load {}", image_path.string()));
      }
   }
   ~ProvinceImage() { stbi_image_free(data_); }
   ProvinceImage(const ProvinceImage&) = delete;
   ProvinceImage& operator=(const ProvinceImage&) = delete;
   ProvinceImage(ProvinceImage&&) = delete;
   ProvinceImage& operator=(ProvinceImage&&) = delete;

   // Spline positions count y from the bottom of the map, the image counts rows from the top.
   [[nodiscard]] vic3::ProvinceId GetProvinceAt(const Point& point) const
   {
      const int x = std::clamp(static_cast<int>(std::floor(point.x)), 0, width_ - 1);
      const int y = std::clamp(height_ - 1 - static_cast<int>(std::floor(point.y)), 0, height_ - 1);
      const int pixel = (y * width_) + x;
      return fmt::format("x{:0>2X}{:0>2X}{:0>2X}",
          data_[pixel * depth_],
          data_[(pixel * depth_) + 1],
          data_[(pixel * depth_) + 2]);
   }

  private:
   unsigned char* data_ = nullptr;
   int width_ = 0;
   int height_ = 0;
   int depth_ = 0;
};

}  // namespace



std::vector<std::vector<vic3::ProvinceId>> vic3::ImportSplineNetwork(const commonItems::ModFilesystem& filesystem)
{
   const std::optional<path> spline_network_path =
       filesystem.GetActualFileLocation("gfx/map/spline_network/spline_network.splnet");
   if (!spline_network_path)
   {
      Log(LogLevel::Warning) << "Could not find gfx/map/spline_network/spline_network.splnet.";
      return {};
   }
   const std::optional<path> provinces_path = filesystem.GetActualFileLocation("map_data/provinces.png");
   if (!provinces_path)
   {
      throw std::runtime_error("Could not find map_data/provinces.png");
   }

   std::ifstream spline_network_file(*spline_network_path, std::ios::binary);
   BinaryReader reader{
       std::vector<char>{std::istreambuf_iterator<char>(spline_network_file), std::istreambuf_iterator<char>()}};
   const Node root = ParseNetwork(reader);

   const ProvinceImage province_image(*provinces_path);
   std::vector<std::vector<ProvinceId>> province_paths;
   for (const std::vector<Point>& points: GetPaths(root, GetPoints(root)))
   {
      std::vector<ProvinceId> provinces;
      for (const Point& point: points)
      {
         if (ProvinceId province = province_image.GetProvinceAt(point);
             provinces.empty() || provinces.back() != province)
         {
            provinces.push_back(std::move(province));
         }
      }
      if (!provinces.empty())
      {
         province_paths.push_back(provinces);
      }
   }

   return province_paths;
}
