#include "src/vic3_world/countries/vic3_country_importer.h"

#include <external/commonItems/CommonRegexes.h>
#include <external/commonItems/Log.h>
#include <external/commonItems/ParserHelpers.h>
#include <external/commonItems/StringUtils.h>
#include <external/fmt/include/fmt/format.h>



namespace
{

vic3::BudgetLevel ParseBudgetLevel(const std::string& level_string)
{
   if (level_string == "very_low")
   {
      return vic3::BudgetLevel::kVeryLow;
   }
   if (level_string == "low")
   {
      return vic3::BudgetLevel::kLow;
   }
   if (level_string == "medium")
   {
      return vic3::BudgetLevel::kMedium;
   }
   if (level_string == "high")
   {
      return vic3::BudgetLevel::kHigh;
   }
   if (level_string == "very_high")
   {
      return vic3::BudgetLevel::kVeryHigh;
   }

   Log(LogLevel::Error) << fmt::format("Unknown budget level {}", level_string);
   return vic3::BudgetLevel::kMedium;
}

}  // namespace


vic3::CountryImporter::CountryImporter()
{
   dynamic_name_parser_.registerKeyword("dynamic_country_name", [this](std::istream& input_stream) {
      options_.dynamic_name = commonItems::getString(input_stream);
   });
   dynamic_name_parser_.registerKeyword("dynamic_country_adjective", [this](std::istream& input_stream) {
      options_.dynamic_adjective = commonItems::getString(input_stream);
   });
   dynamic_name_parser_.registerKeyword("use_overlord_prefix", [this](std::istream& input_stream) {
      options_.use_overlord_prefix = (commonItems::getString(input_stream) == "yes");
   });
   dynamic_name_parser_.registerKeyword("state_region_template", [this](std::istream& input_stream) {
      options_.use_overlord_prefix = (commonItems::getString(input_stream) == "yes");
   });

   country_parser_.registerKeyword("definition", [this](std::istream& input_stream) {
      options_.tag = commonItems::getString(input_stream);
   });
   country_parser_.registerKeyword("dynamic_country_name", [this](std::istream& input_stream) {
      options_.dynamic_name = commonItems::getString(input_stream);
   });
   country_parser_.registerKeyword("dynamic_country_adjective", [this](std::istream& input_stream) {
      options_.dynamic_adjective = commonItems::getString(input_stream);
   });
   country_parser_.registerKeyword("dynamic_name", [this](std::istream& input_stream) {
      dynamic_name_parser_.parseStream(input_stream);
   });
   country_parser_.registerKeyword("map_color", [this](std::istream& input_stream) {
      options_.color = commonItems::Color::Factory{}.getColor(input_stream);
   });
   country_parser_.registerKeyword("states", [this](std::istream& input_stream) {
      for (const auto& state_id: commonItems::getInts(input_stream))
      {
         options_.owned_states.emplace(state_id);
      }
   });
   country_parser_.registerKeyword("capital", [this](std::istream& input_stream) {
      const int64_t temp_number = commonItems::getLlong(input_stream);
      if (temp_number == 4294967295)
      {
         options_.capital_state = -1;
      }
      else
      {
         options_.capital_state = static_cast<int>(temp_number);
      }
   });
   country_parser_.registerKeyword("country_type", [this](std::istream& input_stream) {
      options_.country_type = commonItems::getString(input_stream);
   });
   country_parser_.registerKeyword("government", [this](std::istream& input_stream) {
      options_.government = commonItems::getString(input_stream);
   });
   country_parser_.registerKeyword("tax_level", [this](std::istream& input_stream) {
      options_.tax_level = ParseBudgetLevel(commonItems::getString(input_stream));
   });
   country_parser_.registerKeyword("salaries", [this](std::istream& input_stream) {
      options_.salary_level = ParseBudgetLevel(commonItems::getString(input_stream));
   });
   country_parser_.registerKeyword("mil_salaries", [this](std::istream& input_stream) {
      options_.mil_salary_level = ParseBudgetLevel(commonItems::getString(input_stream));
   });
   country_parser_.registerKeyword("civil_war", [this](std::istream& input_stream) {
      options_.is_civil_war = commonItems::getString(input_stream) == "yes";
   });
   country_parser_.registerKeyword("cultures", [this](std::istream& input_stream) {
      for (const auto& culture_id: commonItems::getInts(input_stream))
      {
         options_.primary_culture_ids.emplace(culture_id);
      }
   });
   country_parser_.registerKeyword("ruler", [this](std::istream& input_stream) {
      const int64_t temp_number = commonItems::getLlong(input_stream);
      if (temp_number == 4294967295)
      {
         options_.head_of_state_id = -1;
      }
      else
      {
         options_.head_of_state_id = static_cast<int>(temp_number);
      }
   });

   country_parser_.registerKeyword("dead", [this](std::istream& input_stream) {
      options_.is_dead = commonItems::getString(input_stream) == "yes";
   });

   /// ---- pop statistics parser ----

   pop_statistics_parser_.registerRegex("population_(lower|middle|upper)_strata",
       [this]([[maybe_unused]] const std::string& unused, std::istream& input_stream) {
          options_.population += static_cast<int64_t>(commonItems::getDouble(input_stream));
       });
   pop_statistics_parser_.registerKeyword("population_radicals", [this](std::istream& input_stream) {
      options_.radicals = static_cast<int64_t>(commonItems::getDouble(input_stream));
   });
   pop_statistics_parser_.registerKeyword("population_loyalists", [this](std::istream& input_stream) {
      options_.loyalists = static_cast<int64_t>(commonItems::getDouble(input_stream));
   });
   pop_statistics_parser_.IgnoreUnregisteredItems();

   country_parser_.registerKeyword("pop_statistics", [this](std::istream& input_stream) {
      pop_statistics_parser_.parseStream(input_stream);
   });

   country_parser_.IgnoreUnregisteredItems();
}


std::optional<vic3::Country> vic3::CountryImporter::ImportCountry(const int number,
    std::istream& input_stream,
    const std::map<std::string, commonItems::Color>& color_definitions)
{
   options_ = {};
   country_parser_.parseStream(input_stream);

   if (options_.color == commonItems::Color())
   {
      if (const auto color_itr = color_definitions.find(options_.tag); color_itr != color_definitions.end())
      {
         options_.color = color_itr->second;
      }
   }

   options_.number = number;

   return Country(options_);
}