#include "src/vic3_world/treaties/treaty_articles_importer.h"

#include <external/commonItems/CommonRegexes.h>
#include <external/commonItems/Log.h>
#include <external/commonItems/Parser.h>
#include <external/commonItems/ParserHelpers.h>
#include <external/fmt/include/fmt/format.h>

#include <sstream>

#include "src/vic3_world/treaties/treaty_article_importer.h"



std::map<int, vic3::TreatyArticle> vic3::ImportTreatyArticles(std::istream& input_stream)
{
   std::map<int, TreatyArticle> treaty_articles;
   TreatyArticleImporter treaty_article_importer;

   commonItems::parser database_parser;
   database_parser.registerRegex(commonItems::integerRegex,
       [&treaty_article_importer, &treaty_articles](const std::string& number_string, std::istream& input_stream) {
          const int id = std::stoi(number_string);
          const std::string treaty_article_string = commonItems::stringOfItem(input_stream).getString();
          if (treaty_article_string.find('{') == std::string::npos)
          {
             return;
          }
          std::istringstream treaty_article_stream(treaty_article_string);

          treaty_articles.emplace(id, treaty_article_importer.ImportTreatyArticle(treaty_article_stream));
       });
   database_parser.IgnoreUnregisteredItems();

   commonItems::parser treaty_articles_parser;
   treaty_articles_parser.registerKeyword("database", [&treaty_articles, &database_parser](std::istream& input_stream) {
      treaty_articles.clear();
      database_parser.parseStream(input_stream);
   });
   treaty_articles_parser.IgnoreUnregisteredItems();
   treaty_articles_parser.parseStream(input_stream);

   Log(LogLevel::Info) << fmt::format("\tImported {} treaty articles.", treaty_articles.size());

   return treaty_articles;
}
