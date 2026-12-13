#include "src/hoi4_world/localizations/localizations_converter.h"

#include <external/commonItems/Localization/LocalizationBlock.h>
#include <external/commonItems/Localization/LocalizationDatabase.h>
#include <external/commonItems/Log.h>
#include <external/fmt/include/fmt/format.h>

#include <algorithm>
#include <cctype>
#include <ranges>
#include <set>
#include <vector>

#include "src/hoi4_world/characters/hoi4_characters_converter.h"
#include "src/support/named_type.h"
#include "src/vic3_world/characters/vic3_character.h"
#include "src/vic3_world/countries/vic3_country.h"



namespace
{


std::optional<std::string> GetOverlordTag(const std::optional<int>& overlord_number,
    const std::map<int, vic3::Country>& vic3_countries)
{
   if (!overlord_number.has_value())
   {
      return std::nullopt;
   }

   if (const auto vic3_overlord_itr = vic3_countries.find(*overlord_number); vic3_overlord_itr != vic3_countries.end())
   {
      return vic3_overlord_itr->second.GetTag();
   }

   return std::nullopt;
}


std::optional<commonItems::LocalizationBlock> GetLocalizationBlock(const std::optional<std::string>& item,
    const commonItems::LocalizationDatabase& vic3_localizations)
{
   if (item.has_value())
   {
      return vic3_localizations.GetLocalizationBlock(*item);
   }

   return std::nullopt;
}


std::optional<commonItems::LocalizationBlock> GetAdjectiveLocalizationBlock(const std::optional<std::string>& item,
    const commonItems::LocalizationDatabase& vic3_localizations)
{
   if (item.has_value())
   {
      return vic3_localizations.GetLocalizationBlock(fmt::format("{}_ADJ", *item));
   }

   return std::nullopt;
}


std::optional<commonItems::LocalizationBlock> GetPrimaryCultureLocalizationBlock(const vic3::Country& country,
    const commonItems::LocalizationDatabase& vic3_localizations)
{
   for (const std::string& culture: country.GetPrimaryCultures())
   {
      if (const auto culture_block = vic3_localizations.GetLocalizationBlock(culture); culture_block.has_value())
      {
         return culture_block;
      }
   }

   return std::nullopt;
}


std::optional<commonItems::LocalizationBlock> GetCapitalLocalizationBlock(const vic3::Country& country,
    const commonItems::LocalizationDatabase& vic3_localizations,
    const std::map<int, vic3::State>& vic3_states)
{
   if (!country.GetCapitalState().has_value())
   {
      return std::nullopt;
   }

   const auto state_itr = vic3_states.find(*country.GetCapitalState());
   if (state_itr == vic3_states.end())
   {
      return std::nullopt;
   }

   return vic3_localizations.GetLocalizationBlock(state_itr->second.GetRegion());
}


bool IsNameTaken(const commonItems::LocalizationBlock& name_block, const std::set<std::string>& taken_names)
{
   return taken_names.contains(name_block.GetLocalization("english"));
}


std::optional<commonItems::LocalizationBlock> CombineLocalizationBlocks(
    const std::optional<commonItems::LocalizationBlock>& first_block,
    const std::optional<commonItems::LocalizationBlock>& second_block)
{
   if (!first_block.has_value() || !second_block.has_value())
   {
      return std::nullopt;
   }

   commonItems::LocalizationBlock combined_block = *first_block;
   // NOLINTBEGIN
   // bugprone-easily-swappable-parameters: The parameters are defined in commonItems
   combined_block.ModifyForEveryLanguage(*second_block,
       [](const std::string& first_localization,
           const std::string& second_localization,
           [[maybe_unused]] const std::string& language) {
          return fmt::format("{} {}", first_localization, second_localization);
       });
   // NOLINTEND
   return combined_block;
}


// Invented descriptors for naming a country after its culture, e.g. "French Front"
std::vector<std::string> GetDescriptors(const std::string& language)
{
   if (language == "braz_por")
   {
      return {"Frente", "Ordem", "Levante", "Estado Dissidente", "Liga", "União"};
   }
   if (language == "french")
   {
      return {"Front", "Ordre", "Soulèvement", "État Dissident", "Ligue", "Union"};
   }
   if (language == "german")
   {
      return {"Front", "Orden", "Aufstand", "Splitterstaat", "Liga", "Union"};
   }
   if (language == "japanese")
   {
      return {"戦線", "結社", "蜂起", "分離国家", "連盟", "連合"};
   }
   if (language == "polish")
   {
      return {"Front", "Zakon", "Powstanie", "Państwo Odłamowe", "Liga", "Unia"};
   }
   if (language == "russian")
   {
      return {"Фронт", "Орден", "Восстание", "Отколовшееся государство", "Лига", "Союз"};
   }
   if (language == "spanish")
   {
      return {"Frente", "Orden", "Levantamiento", "Estado Escindido", "Liga", "Unión"};
   }

   return {"Front", "Order", "Uprising", "Splinter State", "League", "Union"};
}


std::optional<commonItems::LocalizationBlock> BuildDescriptorNameBlock(
    const std::optional<commonItems::LocalizationBlock>& culture_block,
    const std::set<std::string>& taken_names)
{
   if (!culture_block.has_value())
   {
      return std::nullopt;
   }

   const size_t num_descriptors = GetDescriptors("english").size();
   for (size_t descriptor_index = 0; descriptor_index < num_descriptors; ++descriptor_index)
   {
      commonItems::LocalizationBlock name_block = *culture_block;
      name_block.ModifyForEveryLanguage(
          [descriptor_index](const std::string& culture_localization, const std::string& language) {
             const std::string descriptor = GetDescriptors(language).at(descriptor_index);
             if (language == "braz_por" || language == "french" || language == "spanish")
             {
                return fmt::format("{} {}", descriptor, culture_localization);
             }
             return fmt::format("{} {}", culture_localization, descriptor);
          });
      if (!IsNameTaken(name_block, taken_names))
      {
         return name_block;
      }
   }

   return std::nullopt;
}


// Dynamic countries (such as successful revolutionaries) can lack both a localized definition and a dynamic name.
// Name them, in order of preference, with the first name no other country uses:
//    1. primary culture and government ("French Anarchist Commune")
//    2. capital state, which is what Vic3 shows ("Western Serbia")
//    3. government ("Anarchist Commune")
//    4. primary culture and an invented descriptor ("French Front")
commonItems::LocalizationBlock BuildFallbackNameBlock(const std::string& hoi4_country,
    const vic3::Country& country,
    const commonItems::LocalizationDatabase& vic3_localizations,
    const std::map<int, vic3::State>& vic3_states,
    const std::set<std::string>& taken_names)
{
   const std::optional<commonItems::LocalizationBlock> culture_block =
       GetPrimaryCultureLocalizationBlock(country, vic3_localizations);
   const std::optional<commonItems::LocalizationBlock> government_block =
       GetLocalizationBlock(country.GetGovernment(), vic3_localizations);

   const std::vector<std::optional<commonItems::LocalizationBlock>> candidate_blocks{
       CombineLocalizationBlocks(culture_block, government_block),
       GetCapitalLocalizationBlock(country, vic3_localizations, vic3_states),
       government_block,
       BuildDescriptorNameBlock(culture_block, taken_names),
   };
   if (const auto candidate_itr = std::ranges::find_if(candidate_blocks,
           [&taken_names](const std::optional<commonItems::LocalizationBlock>& candidate_block) {
              return candidate_block.has_value() && !IsNameTaken(*candidate_block, taken_names);
           });
       candidate_itr != candidate_blocks.end())
   {
      return **candidate_itr;
   }

   Log(LogLevel::Warning) << fmt::format("Could not find a name for {} ({}).", hoi4_country, country.GetTag());
   return {hoi4_country, "english"};
}


bool HasOwnName(int vic3_country_number,
    const std::map<int, vic3::Country>& vic3_countries,
    const commonItems::LocalizationDatabase& vic3_localizations)
{
   const auto vic3_country_itr = vic3_countries.find(vic3_country_number);
   if (vic3_country_itr == vic3_countries.end())
   {
      return true;
   }

   return GetLocalizationBlock(vic3_country_itr->second.GetDynamicName(), vic3_localizations).has_value() ||
          GetLocalizationBlock(vic3_country_itr->second.GetTag(), vic3_localizations).has_value();
}


using Placeholder = NamedType<std::string, struct PlaceholderParameter>;
using BaseLocalization = NamedType<std::string, struct BaseLocalizationParameter>;
using ModifyingLocalization = NamedType<std::string, struct ModifyingLocalizationParameter>;
using Language = NamedType<std::string, struct LanguageParameter>;

std::string ModificationFunction(const Placeholder& placeholder,
    const BaseLocalization& base_localization,
    const ModifyingLocalization& modifying_localization)
{
   std::string updated_localization(base_localization.Get());
   if (updated_localization.find(placeholder.Get()) == std::string::npos)
   {
      return updated_localization;
   }

   return updated_localization.replace(updated_localization.find(placeholder.Get()),
       placeholder.Get().size(),
       modifying_localization.Get());
}


std::string LoweringModificationFunction(const Placeholder& placeholder,
    const BaseLocalization& base_localization,
    const ModifyingLocalization& modifying_localization)
{
   std::string updated_localization(base_localization.Get());
   if (updated_localization.find(placeholder.Get()) == std::string::npos)
   {
      return updated_localization;
   }

   std::string lowercase_modifying_localization{modifying_localization.Get()};
#pragma warning(push)
#pragma warning(disable : 4242)
   std::ranges::transform(lowercase_modifying_localization, lowercase_modifying_localization.begin(), ::tolower);
#pragma warning(push)

   return updated_localization.replace(updated_localization.find(placeholder.Get()),
       placeholder.Get().size(),
       lowercase_modifying_localization);
}


std::string OverlordModificationFunction(const BaseLocalization& base_localization,
    const ModifyingLocalization& modifying_localization,
    const Language& language)
{
   std::string language_string(language.Get());
   if (language_string == "braz_por" || language_string == "french" || language_string == "spanish")
   {
      return fmt::format("{} {}", base_localization.Get(), modifying_localization.Get());
   }

   return fmt::format("{} {}", modifying_localization.Get(), base_localization.Get());
}


commonItems::LocalizationDatabase ConvertCountryLocalizations(
    const commonItems::LocalizationDatabase& vic3_localizations,
    const std::map<int, std::string>& country_mappings,
    const std::map<int, vic3::Country>& vic3_countries,
    const std::map<int, vic3::State>& vic3_states)
{
   commonItems::LocalizationDatabase country_localizations("english",
       {"braz_por", "french", "german", "japanese", "polish", "russian", "spanish"});

   // countries without a name of their own go last, so their constructed names can avoid every other country's name
   std::vector<std::pair<int, std::string>> ordered_country_mappings(country_mappings.begin(), country_mappings.end());
   std::ranges::stable_partition(ordered_country_mappings,
       [&vic3_countries, &vic3_localizations](const std::pair<int, std::string>& country_mapping) {
          return HasOwnName(country_mapping.first, vic3_countries, vic3_localizations);
       });

   std::set<std::string> taken_names;
   for (const auto& [vic3_country_number, hoi4_country]: ordered_country_mappings)
   {
      std::string vic3_country_tag;
      const auto vic3_country_itr = vic3_countries.find(vic3_country_number);
      if (vic3_country_itr != vic3_countries.end())
      {
         vic3_country_tag = vic3_country_itr->second.GetTag();
      }
      else
      {
         continue;
      }
      const vic3::Country& vic3_country = vic3_country_itr->second;
      const std::optional<std::string> vic3_overlord_tag = GetOverlordTag(vic3_country.GetOverlord(), vic3_countries);

      const auto& country_localization_block = GetLocalizationBlock(vic3_country_tag, vic3_localizations);
      const auto& adjective_localization_block = GetAdjectiveLocalizationBlock(vic3_country_tag, vic3_localizations);
      const auto& dynamic_name_block = GetLocalizationBlock(vic3_country.GetDynamicName(), vic3_localizations);
      const auto& dynamic_adjective_block =
          GetLocalizationBlock(vic3_country.GetDynamicAdjective(), vic3_localizations);
      const auto& overlord_adjective_block = GetAdjectiveLocalizationBlock(vic3_overlord_tag, vic3_localizations);

      commonItems::LocalizationBlock name_block(hoi4_country, "english");
      if (dynamic_name_block.has_value())
      {
         name_block = *dynamic_name_block;
         // NOLINTBEGIN
         // bugprone-easily-swappable-parameters: The parameters are defined in commonItems
         if (country_localization_block.has_value())
         {
            name_block.ModifyForEveryLanguage(*country_localization_block,
                [](const std::string& base_localization,
                    const std::string& modifying_localization,
                    [[maybe_unused]] const std::string& language) {
                   return ModificationFunction(Placeholder{"[COUNTRY.GetDefinition.GetName]"},
                       BaseLocalization{base_localization},
                       ModifyingLocalization{modifying_localization});
                });
            name_block.ModifyForEveryLanguage(*country_localization_block,
                [](const std::string& base_localization,
                    const std::string& modifying_localization,
                    [[maybe_unused]] const std::string& language) {
                   return LoweringModificationFunction(Placeholder{"[COUNTRY.GetDefinition.GetName|l]"},
                       BaseLocalization{base_localization},
                       ModifyingLocalization{modifying_localization});
                });
            name_block.ModifyForEveryLanguage(*country_localization_block,
                [](const std::string& base_localization,
                    const std::string& modifying_localization,
                    [[maybe_unused]] const std::string& language) {
                   return ModificationFunction(Placeholder{"$NAME$"},
                       BaseLocalization{base_localization},
                       ModifyingLocalization{modifying_localization});
                });
         }
         if (adjective_localization_block.has_value())
         {
            name_block.ModifyForEveryLanguage(*adjective_localization_block,
                [](const std::string& base_localization,
                    const std::string& modifying_localization,
                    [[maybe_unused]] const std::string& language) {
                   return ModificationFunction(Placeholder{"[COUNTRY.GetDefinition.GetAdjective]"},
                       BaseLocalization{base_localization},
                       ModifyingLocalization{modifying_localization});
                });
            name_block.ModifyForEveryLanguage(*adjective_localization_block,
                [](const std::string& base_localization,
                    const std::string& modifying_localization,
                    [[maybe_unused]] const std::string& language) {
                   return LoweringModificationFunction(Placeholder{"[COUNTRY.GetDefinition.GetAdjective|l]"},
                       BaseLocalization{base_localization},
                       ModifyingLocalization{modifying_localization});
                });
            name_block.ModifyForEveryLanguage(*adjective_localization_block,
                [](const std::string& base_localization,
                    const std::string& modifying_localization,
                    [[maybe_unused]] const std::string& language) {
                   return ModificationFunction(Placeholder{"$ADJECTIVE$"},
                       BaseLocalization{base_localization},
                       ModifyingLocalization{modifying_localization});
                });
         }
         // NOLINTEND
      }
      else if (country_localization_block.has_value())
      {
         name_block = *country_localization_block;
      }
      else
      {
         name_block = BuildFallbackNameBlock(hoi4_country, vic3_country, vic3_localizations, vic3_states, taken_names);
      }

      const commonItems::LocalizationBlock unprefixed_name_block = name_block;

      if (vic3_country.GetUseOverlordPrefix() && overlord_adjective_block.has_value())
      {
         name_block.ModifyForEveryLanguage(*overlord_adjective_block,
             [](const std::string& base_localization,
                 const std::string& modifying_localization,
                 const std::string& language) {
                return OverlordModificationFunction(BaseLocalization{base_localization},
                    ModifyingLocalization{modifying_localization},
                    Language{language});
             });
      }

      taken_names.insert(name_block.GetLocalization("english"));
      country_localizations.AddOrModifyLocalizationBlock(hoi4_country, name_block);
      country_localizations.AddOrModifyLocalizationBlock(fmt::format("{}_DEF", hoi4_country), name_block);

      commonItems::LocalizationBlock adjective_block(fmt::format("{}_ADJ", hoi4_country), "english");
      // NOLINTBEGIN
      // bugprone-easily-swappable-parameters: The parameters are defined in commonItems
      if (dynamic_adjective_block.has_value())
      {
         adjective_block = *dynamic_adjective_block;
         if (country_localization_block.has_value())
         {
            adjective_block.ModifyForEveryLanguage(*country_localization_block,
                [](const std::string& base_localization,
                    const std::string& modifying_localization,
                    [[maybe_unused]] const std::string& language) {
                   return ModificationFunction(Placeholder{"[COUNTRY.GetDefinition.GetName]"},
                       BaseLocalization{base_localization},
                       ModifyingLocalization{modifying_localization});
                });
            adjective_block.ModifyForEveryLanguage(*country_localization_block,
                [](const std::string& base_localization,
                    const std::string& modifying_localization,
                    [[maybe_unused]] const std::string& language) {
                   return LoweringModificationFunction(Placeholder{"[COUNTRY.GetDefinition.GetName|l]"},
                       BaseLocalization{base_localization},
                       ModifyingLocalization{modifying_localization});
                });
            adjective_block.ModifyForEveryLanguage(*country_localization_block,
                [](const std::string& base_localization,
                    const std::string& modifying_localization,
                    [[maybe_unused]] const std::string& language) {
                   return ModificationFunction(Placeholder{"$NAME$"},
                       BaseLocalization{base_localization},
                       ModifyingLocalization{modifying_localization});
                });
         }
         if (adjective_localization_block.has_value())
         {
            adjective_block.ModifyForEveryLanguage(*adjective_localization_block,
                [](const std::string& base_localization,
                    const std::string& modifying_localization,
                    [[maybe_unused]] const std::string& language) {
                   return ModificationFunction(Placeholder{"[COUNTRY.GetDefinition.GetAdjective]"},
                       BaseLocalization{base_localization},
                       ModifyingLocalization{modifying_localization});
                });
            adjective_block.ModifyForEveryLanguage(*adjective_localization_block,
                [](const std::string& base_localization,
                    const std::string& modifying_localization,
                    [[maybe_unused]] const std::string& language) {
                   return LoweringModificationFunction(Placeholder{"[COUNTRY.GetDefinition.GetAdjective|l]"},
                       BaseLocalization{base_localization},
                       ModifyingLocalization{modifying_localization});
                });
            adjective_block.ModifyForEveryLanguage(*adjective_localization_block,
                [](const std::string& base_localization,
                    const std::string& modifying_localization,
                    [[maybe_unused]] const std::string& language) {
                   return ModificationFunction(Placeholder{"$ADJECTIVE$"},
                       BaseLocalization{base_localization},
                       ModifyingLocalization{modifying_localization});
                });
         }
      }
      // NOLINTEND
      else if (adjective_localization_block.has_value())
      {
         adjective_block = *adjective_localization_block;
      }
      else
      {
         adjective_block =
             GetPrimaryCultureLocalizationBlock(vic3_country, vic3_localizations).value_or(unprefixed_name_block);
      }

      if (vic3_country.GetUseOverlordPrefix() && overlord_adjective_block.has_value())
      {
         adjective_block.ModifyForEveryLanguage(*overlord_adjective_block,
             [](const std::string& base_localization,
                 const std::string& modifying_localization,
                 const std::string& language) {
                return OverlordModificationFunction(BaseLocalization{base_localization},
                    ModifyingLocalization{modifying_localization},
                    Language{language});
             });
      }

      country_localizations.AddOrModifyLocalizationBlock(fmt::format("{}_ADJ", hoi4_country), adjective_block);
   }

   return country_localizations;
}


commonItems::LocalizationDatabase ConvertStateLocalizations(const commonItems::LocalizationDatabase& vic3_localizations,
    const std::map<std::string, std::string>& hoi4_state_names_to_vic3_state_names)
{
   commonItems::LocalizationDatabase state_localizations("english",
       {"braz_por", "french", "german", "japanese", "polish", "russian", "spanish"});

   for (const auto& [hoi4_state_name, vic3_state_name]: hoi4_state_names_to_vic3_state_names)
   {
      const auto& state_localization_block = vic3_localizations.GetLocalizationBlock(vic3_state_name);
      if (!state_localization_block)
      {
         continue;
      }

      state_localizations.AddOrModifyLocalizationBlock(hoi4_state_name, *state_localization_block);
   }

   return state_localizations;
}



commonItems::LocalizationDatabase ConvertVictoryPointLocalizations(
    const commonItems::LocalizationDatabase& vic3_localizations,
    const std::map<std::string, vic3::StateRegion>& vic3_state_regions,
    const mappers::ProvinceMapper& province_mapper)
{
   commonItems::LocalizationDatabase victory_point_localizations("english",
       {"braz_por", "french", "german", "japanese", "polish", "russian", "spanish"});

   int skipped = 0;

   std::vector<std::tuple<int, std::string, std::string>> significant_provinces;
   for (const auto& [region_name, state_region]: vic3_state_regions)
   {
      // gather the significant provinces and translate them to hoi4 provinces
      for (const auto& [vic3_province, type]: state_region.GetSignificantProvinces())
      {
         const auto& hoi4_provinces = province_mapper.GetVic3ToHoi4ProvinceMapping(vic3_province);
         if (hoi4_provinces.empty())
         {
            ++skipped;
            continue;
         }

         significant_provinces.emplace_back(*hoi4_provinces.begin(), type, region_name);
      }
   }

   // some might share a province, so put the more significant ones later to override the less significant ones
   std::ranges::sort(significant_provinces,
       [](const std::tuple<int, std::string, std::string>& a, const std::tuple<int, std::string, std::string>& b) {
          const std::string& a_type = std::get<1>(a);
          const std::string& b_type = std::get<1>(b);
          if (a_type == b_type)
          {
             return std::get<0>(a) > std::get<0>(b);
          }
          if (a_type == "city")
          {
             return false;
          }
          if (b_type == "city")
          {
             return true;
          }
          if (a_type == "port")
          {
             return false;
          }
          if (b_type == "port")
          {
             return true;
          }
          return a_type > b_type;
       });

   // apply the localizations
   for (const auto& [province, type, region_name]: significant_provinces)
   {
      const auto& vic3_localization =
          vic3_localizations.GetLocalizationBlock(fmt::format("HUB_NAME_{}_{}", region_name, type));
      if (!vic3_localization.has_value())
      {
         ++skipped;
         continue;
      }

      victory_point_localizations.AddOrModifyLocalizationBlock(fmt::format("VICTORY_POINTS_{}", province),
          *vic3_localization);
   }

   Log(LogLevel::Info) << skipped << " VP localizations were skipped.";

   return victory_point_localizations;
}


commonItems::LocalizationDatabase ConvertCharacterLocalizations(
    const commonItems::LocalizationDatabase& vic3_localizations,
    const std::map<int, vic3::Character>& vic3_characters)
{
   commonItems::LocalizationDatabase character_localizations("english",
       {"braz_por", "french", "german", "japanese", "polish", "russian", "spanish"});

   for (const auto& character: vic3_characters | std::views::values)
   {
      const auto& first_name_localization_block = vic3_localizations.GetLocalizationBlock(character.GetFirstName());
      if (!first_name_localization_block)
      {
         continue;
      }
      character_localizations.AddOrModifyLocalizationBlock(character.GetFirstName(), *first_name_localization_block);

      const auto& last_name_localization_block = vic3_localizations.GetLocalizationBlock(character.GetLastName());
      if (!last_name_localization_block)
      {
         continue;
      }
      character_localizations.AddOrModifyLocalizationBlock(character.GetLastName(), *last_name_localization_block);

      const auto& first_key = first_name_localization_block->GetKey();
      const auto& last_key = last_name_localization_block->GetKey();
      commonItems::LocalizationBlock name_localization_block(fmt::format("{}_{}", first_key, last_key),
          *first_name_localization_block);

      name_localization_block.ModifyForEveryLanguage([&first_key, &last_key]([[maybe_unused]] const std::string& unused,
                                                         [[maybe_unused]] const std::string& language) {
         return fmt::format("${}$ ${}$", first_key, last_key);
      });
      character_localizations.AddOrModifyLocalizationBlock(name_localization_block.GetKey(), name_localization_block);
   }
   return character_localizations;
}


commonItems::LocalizationDatabase ConvertIdeaLocalizations(const commonItems::LocalizationDatabase& vic3_localizations,
    const std::map<std::string, hoi4::Country>& hoi4_countries,
    const std::map<int, hoi4::Character>& hoi4_characters)
{
   commonItems::LocalizationDatabase idea_localizations("english",
       {"braz_por", "french", "german", "japanese", "polish", "russian", "spanish"});

   commonItems::LocalizationBlock male_localization_block("king", "english");
   male_localization_block.ModifyLocalization("english", "King {}");
   male_localization_block.ModifyLocalization("braz_por", "Rei {}");
   male_localization_block.ModifyLocalization("french", "Roi {}");
   male_localization_block.ModifyLocalization("german", "König {}");
   male_localization_block.ModifyLocalization("japanese", "{} 王");
   male_localization_block.ModifyLocalization("polish", "Król {}");
   male_localization_block.ModifyLocalization("russian", "Король {}");
   male_localization_block.ModifyLocalization("spanish", "Rey {}");

   commonItems::LocalizationBlock female_localization_block("queen", "english");
   female_localization_block.ModifyLocalization("english", "Queen {}");
   female_localization_block.ModifyLocalization("braz_por", "Rainha {}");
   female_localization_block.ModifyLocalization("french", "Reine {}");
   female_localization_block.ModifyLocalization("german", "Königin {}");
   female_localization_block.ModifyLocalization("japanese", "{} 女王");
   female_localization_block.ModifyLocalization("polish", "Królowa {}");
   female_localization_block.ModifyLocalization("russian", "Королева {}");
   female_localization_block.ModifyLocalization("spanish", "Reina {}");

   commonItems::LocalizationBlock male_localization_description_block("king", "english");
   male_localization_description_block.ModifyLocalization("english",
       "Rallying around the King of [{}.GetName] and the [{}.GetAdjective] Dominions, the [{}.GetAdjective] people "
       "stand united and proud of their imperial legacy.");
   male_localization_description_block.ModifyLocalization("braz_por",
       "Reunindo-se em torno do Rei da [{}.GetName] e dos Domínios [{}.GetAdjective], o povo [{}.GetAdjective] se "
       "mantém unido e orgulhoso de seu legado imperial.");
   male_localization_description_block.ModifyLocalization("french",
       "Rassemblant autour du Roi de [{}.GetName] et des colonies [{}.GetAdjective]s, la nation [{}.GetAdjective] est "
       "unie et fière de son héritage impérial.");
   male_localization_description_block.ModifyLocalization("german",
       "Das [{}.GetAdjective]e Volk versammelt sich um den König von [{}.GetName] und die [{}.GetAdjective]e Kolonien "
       "und ist vereint und stolz auf sein kaiserliches Erbe.");
   male_localization_description_block.ModifyLocalization("japanese",
       "[{}.GetName]の国王と[{}.GetAdjective]の領土の周りに結集し、[{}.GetAdjective]"
       "人は団結し、帝国の遺産を誇りに思っています");
   male_localization_description_block.ModifyLocalization("polish",
       "Gromadząc się wokół Króla [{}.GetName] i [{}.GetAdjective]ich Dominiów, [{}.GetAdjective] są zjednoczeni i "
       "dumni ze swojego imperialnego dziedzictwa.");
   male_localization_description_block.ModifyLocalization("russian",
       "Сплотившись вокруг Короля [{}.GetName] и [{}.GetAdjective]их Доминионов, [{}.GetAdjective]ий народ "
       "объединяется и гордится своим имперским наследием.");
   male_localization_description_block.ModifyLocalization("spanish",
       "Reunida en torno al Rey de [{}.GetName] y las tierras [{}.GetAdjective]s, la nación [{}.GetAdjective] está "
       "unida y orgullosa de su legado imperial.");

   commonItems::LocalizationBlock female_localization_description_block("queen", "english");
   female_localization_description_block.ModifyLocalization("english",
       "Rallying around the Queen of [{}.GetName] and the [{}.GetAdjective] Dominions, the [{}.GetAdjective] people "
       "stand united and proud of their imperial legacy.");
   female_localization_description_block.ModifyLocalization("braz_por",
       "Reunindo-se em torno da Rainha da [{}.GetName] e dos Domínios [{}.GetAdjective], o povo [{}.GetAdjective] se "
       "mantém unido e orgulhoso de seu legado imperial.");
   female_localization_description_block.ModifyLocalization("french",
       "Rassemblant autour de la Reine de [{}.GetName] et des colonies [{}.GetAdjective]s, la nation [{}.GetAdjective] "
       "est unie et fière de son héritage impérial.");
   female_localization_description_block.ModifyLocalization("german",
       "Das [{}.GetAdjective]e Volk versammelt sich um die Königin von [{}.GetName] und die [{}.GetAdjective]e "
       "Kolonien und ist vereint und stolz auf sein kaiserliches Erbe.");
   female_localization_description_block.ModifyLocalization("japanese",
       "[{}.GetName]の女王と[{}.GetAdjective]の領土の周りに結集し、[{}.GetAdjective]"
       "人は団結し、帝国の遺産を誇りに思っています");
   female_localization_description_block.ModifyLocalization("polish",
       "Gromadząc się wokół Królowej [{}.GetName] i [{}.GetAdjective]ich Dominiów, [{}.GetAdjective] są zjednoczeni i "
       "dumni ze swojego imperialnego dziedzictwa.");
   female_localization_description_block.ModifyLocalization("russian",
       "Сплотившись вокруг Королевы [{}.GetName] и [{}.GetAdjective]их Доминионов, [{}.GetAdjective]ий народ "
       "объединяется и гордится своим имперским наследием.");
   female_localization_description_block.ModifyLocalization("spanish",
       "Reunida en torno a la Reina de [{}.GetName] y las tierras [{}.GetAdjective]s, la nación [{}.GetAdjective] está "
       "unida y orgullosa de su legado imperial.");

   for (const auto& [tag, country]: hoi4_countries)
   {
      const std::optional<int64_t>& monarch_idea_id = country.GetMonarchIdeaIds();
      if (!monarch_idea_id.has_value())
      {
         continue;
      }

      const auto monarch_itr = hoi4_characters.find(static_cast<int>(*monarch_idea_id));
      if (monarch_itr == hoi4_characters.end())
      {
         continue;
      }

      const std::string monarch_idea_name = hoi4::GetMonarchIdeaName(tag, monarch_itr->second);
      commonItems::LocalizationBlock name_localization_block(monarch_idea_name, "english");
      if (!monarch_itr->second.IsFemale())
      {
         name_localization_block.CopyFrom(male_localization_block);
      }
      else
      {
         name_localization_block.CopyFrom(female_localization_block);
      }

      const std::optional<commonItems::LocalizationBlock>& first_name =
          vic3_localizations.GetLocalizationBlock(monarch_itr->second.GetFirstName());
      if (!first_name.has_value())
      {
         continue;
      }

      const std::optional<commonItems::LocalizationBlock>& last_name =
          vic3_localizations.GetLocalizationBlock(monarch_itr->second.GetLastName());
      if (!last_name.has_value())
      {
         continue;
      }
      commonItems::LocalizationBlock combined_name(*first_name);

      // NOLINTBEGIN
      // bugprone-easily-swappable-parameters: The parameters are defined in commonItems
      combined_name.ModifyForEveryLanguage(*last_name,
          [](const std::string& base_localization,
              const std::string& modifying_localization,
              [[maybe_unused]] const std::string& language) {
             return fmt::format("{} {}", base_localization, modifying_localization);
          });

      name_localization_block.ModifyForEveryLanguage(combined_name,
          [](const std::string& base_localization,
              const std::string& modifying_localization,
              [[maybe_unused]] const std::string& language) {
             return fmt::vformat(base_localization, fmt::make_format_args(modifying_localization));
          });
      idea_localizations.AddOrModifyLocalizationBlock(name_localization_block.GetKey(), name_localization_block);
      // NOLINTEND

      const std::string monarch_idea_description = fmt::format("{}_desc", monarch_idea_name);
      commonItems::LocalizationBlock description_localization_block(monarch_idea_description, "english");
      if (!monarch_itr->second.IsFemale())
      {
         description_localization_block.CopyFrom(male_localization_description_block);
      }
      else
      {
         description_localization_block.CopyFrom(female_localization_description_block);
      }
      description_localization_block.ModifyForEveryLanguage(
          [tag](const std::string& base_localization, [[maybe_unused]] const std::string& language) {
             return fmt::vformat(base_localization, fmt::make_format_args(tag, tag, tag));
          });
      idea_localizations.AddOrModifyLocalizationBlock(description_localization_block.GetKey(),
          description_localization_block);
   }

   return idea_localizations;
}



// Names a faction after its leader, e.g. "British Alliance", for languages that put the noun first and those that
// don't.
commonItems::LocalizationBlock BuildFactionNameBlock(const std::string& key,
    const commonItems::LocalizationBlock& adjective_block,
    const std::map<std::string, std::string>& nouns)
{
   commonItems::LocalizationBlock name_block(key, adjective_block);
   name_block.ModifyForEveryLanguage([&nouns](const std::string& adjective, const std::string& language) {
      const auto noun_itr = nouns.find(language);
      const std::string& noun = noun_itr != nouns.end() ? noun_itr->second : nouns.at("english");
      if (language == "braz_por" || language == "french" || language == "spanish")
      {
         return fmt::format("{} {}", noun, adjective);
      }
      if (language == "japanese")
      {
         return fmt::format("{}{}", adjective, noun);
      }
      return fmt::format("{} {}", adjective, noun);
   });
   return name_block;
}


using FactionNouns = std::map<std::string, std::string>;  // language -> noun


// Five kinds of faction per ideology, so factions read like their members: democracies form alliances, communists
// form blocs, fascists form axes. Anything else (monarchies, authoritarian regimes) gets the neutrality names.
const std::map<std::string, std::vector<FactionNouns>>& GetFactionNouns()
{
   static const std::map<std::string, std::vector<FactionNouns>> kFactionNouns{
       {"democratic",
           {
               {{"english", "Alliance"},
                   {"braz_por", "Aliança"},
                   {"french", "Alliance"},
                   {"german", "Allianz"},
                   {"japanese", "同盟"},
                   {"polish", "Sojusz"},
                   {"russian", "союз"},
                   {"spanish", "Alianza"}},
               {{"english", "Entente"},
                   {"braz_por", "Entente"},
                   {"french", "Entente"},
                   {"german", "Entente"},
                   {"japanese", "協商"},
                   {"polish", "Ententa"},
                   {"russian", "Антанта"},
                   {"spanish", "Entente"}},
               {{"english", "Accord"},
                   {"braz_por", "Acordo"},
                   {"french", "Accord"},
                   {"german", "Abkommen"},
                   {"japanese", "協定"},
                   {"polish", "Porozumienie"},
                   {"russian", "соглашение"},
                   {"spanish", "Acuerdo"}},
               {{"english", "Concord"},
                   {"braz_por", "Concórdia"},
                   {"french", "Concorde"},
                   {"german", "Eintracht"},
                   {"japanese", "協和"},
                   {"polish", "Zgoda"},
                   {"russian", "согласие"},
                   {"spanish", "Concordia"}},
               {{"english", "League"},
                   {"braz_por", "Liga"},
                   {"french", "Ligue"},
                   {"german", "Liga"},
                   {"japanese", "連盟"},
                   {"polish", "Liga"},
                   {"russian", "лига"},
                   {"spanish", "Liga"}},
           }},
       {"communism",
           {
               {{"english", "Bloc"},
                   {"braz_por", "Bloco"},
                   {"french", "Bloc"},
                   {"german", "Block"},
                   {"japanese", "ブロック"},
                   {"polish", "Blok"},
                   {"russian", "блок"},
                   {"spanish", "Bloque"}},
               {{"english", "Fraternal Union"},
                   {"braz_por", "União Fraterna"},
                   {"french", "Union fraternelle"},
                   {"german", "Bruderbund"},
                   {"japanese", "友好連合"},
                   {"polish", "Bratni Związek"},
                   {"russian", "братский союз"},
                   {"spanish", "Unión Fraternal"}},
               {{"english", "Workers' Pact"},
                   {"braz_por", "Pacto Operário"},
                   {"french", "Pacte ouvrier"},
                   {"german", "Arbeiterpakt"},
                   {"japanese", "労働者協定"},
                   {"polish", "Pakt Robotniczy"},
                   {"russian", "рабочий пакт"},
                   {"spanish", "Pacto Obrero"}},
               {{"english", "Socialist Commonwealth"},
                   {"braz_por", "Comunidade Socialista"},
                   {"french", "Communauté socialiste"},
                   {"german", "Sozialistische Gemeinschaft"},
                   {"japanese", "社会主義共同体"},
                   {"polish", "Wspólnota Socjalistyczna"},
                   {"russian", "социалистическое содружество"},
                   {"spanish", "Comunidad Socialista"}},
               {{"english", "Red Front"},
                   {"braz_por", "Frente Vermelha"},
                   {"french", "Front rouge"},
                   {"german", "Rote Front"},
                   {"japanese", "赤色戦線"},
                   {"polish", "Czerwony Front"},
                   {"russian", "красный фронт"},
                   {"spanish", "Frente Rojo"}},
           }},
       {"fascism",
           {
               {{"english", "Axis"},
                   {"braz_por", "Eixo"},
                   {"french", "Axe"},
                   {"german", "Achse"},
                   {"japanese", "枢軸"},
                   {"polish", "Oś"},
                   {"russian", "ось"},
                   {"spanish", "Eje"}},
               {{"english", "Steel Pact"},
                   {"braz_por", "Pacto de Aço"},
                   {"french", "Pacte d'acier"},
                   {"german", "Stahlpakt"},
                   {"japanese", "鋼鉄協定"},
                   {"polish", "Pakt Stalowy"},
                   {"russian", "стальной пакт"},
                   {"spanish", "Pacto de Acero"}},
               {{"english", "New Order"},
                   {"braz_por", "Nova Ordem"},
                   {"french", "Ordre nouveau"},
                   {"german", "Neuordnung"},
                   {"japanese", "新秩序"},
                   {"polish", "Nowy Ład"},
                   {"russian", "новый порядок"},
                   {"spanish", "Nuevo Orden"}},
               {{"english", "Anti-Comintern Pact"},
                   {"braz_por", "Pacto Anticomintern"},
                   {"french", "Pacte anti-Komintern"},
                   {"german", "Antikominternpakt"},
                   {"japanese", "防共協定"},
                   {"polish", "Pakt Antykominternowski"},
                   {"russian", "антикоминтерновский пакт"},
                   {"spanish", "Pacto Antikomintern"}},
               {{"english", "Iron League"},
                   {"braz_por", "Liga de Ferro"},
                   {"french", "Ligue de fer"},
                   {"german", "Eiserner Bund"},
                   {"japanese", "鉄の同盟"},
                   {"polish", "Żelazna Liga"},
                   {"russian", "железная лига"},
                   {"spanish", "Liga de Hierro"}},
           }},
       {"neutrality",
           {
               {{"english", "Coalition"},
                   {"braz_por", "Coligação"},
                   {"french", "Coalition"},
                   {"german", "Koalition"},
                   {"japanese", "連合"},
                   {"polish", "Koalicja"},
                   {"russian", "коалиция"},
                   {"spanish", "Coalición"}},
               {{"english", "Holy Alliance"},
                   {"braz_por", "Santa Aliança"},
                   {"french", "Sainte-Alliance"},
                   {"german", "Heilige Allianz"},
                   {"japanese", "神聖同盟"},
                   {"polish", "Święte Przymierze"},
                   {"russian", "священный союз"},
                   {"spanish", "Santa Alianza"}},
               {{"english", "Concert"},
                   {"braz_por", "Concerto"},
                   {"french", "Concert"},
                   {"german", "Konzert"},
                   {"japanese", "協調"},
                   {"polish", "Koncert"},
                   {"russian", "концерт"},
                   {"spanish", "Concierto"}},
               {{"english", "Compact"},
                   {"braz_por", "Pacto"},
                   {"french", "Pacte"},
                   {"german", "Pakt"},
                   {"japanese", "盟約"},
                   {"polish", "Pakt"},
                   {"russian", "пакт"},
                   {"spanish", "Pacto"}},
               {{"english", "Union"},
                   {"braz_por", "União"},
                   {"french", "Union"},
                   {"german", "Union"},
                   {"japanese", "合同"},
                   {"polish", "Unia"},
                   {"russian", "уния"},
                   {"spanish", "Unión"}},
           }},
   };
   return kFactionNouns;
}


// Picks one of the faction kinds of the leader's ideology. The pick depends only on the leader's tag, so it is the
// same in every conversion.
const FactionNouns& PickFactionNouns(const hoi4::Country& leader)
{
   const std::string& ideology = leader.GetIdeology();
   const std::string& tag = leader.GetTag();
   const std::map<std::string, std::vector<FactionNouns>>& faction_nouns = GetFactionNouns();
   auto ideology_itr = faction_nouns.find(ideology);
   if (ideology_itr == faction_nouns.end())
   {
      ideology_itr = faction_nouns.find("neutrality");
   }

   int tag_sum = 0;
   for (const char character: tag)
   {
      tag_sum += static_cast<unsigned char>(character);
   }
   const std::vector<FactionNouns>& choices = ideology_itr->second;
   return choices.at(static_cast<size_t>(tag_sum) % choices.size());
}


// <TAG>_alliance_faction, the name of the faction of allies a great power leads at the start.
void ConvertFactionLocalizations(const std::map<std::string, hoi4::Country>& hoi4_countries,
    commonItems::LocalizationDatabase& country_localizations)
{
   for (const auto& [tag, country]: hoi4_countries)
   {
      const std::optional<commonItems::LocalizationBlock> adjective_block =
          country_localizations.GetLocalizationBlock(fmt::format("{}_ADJ", tag));

      if (!country.GetFactionMembers().empty() && adjective_block.has_value())
      {
         const std::string key = fmt::format("{}_alliance_faction", tag);
         country_localizations.AddOrModifyLocalizationBlock(key,
             BuildFactionNameBlock(key, *adjective_block, PickFactionNouns(country)));
      }
   }
}

}  // namespace



hoi4::Localizations hoi4::ConvertLocalizations(const commonItems::LocalizationDatabase& vic3_localizations,
    const std::map<int, std::string>& country_mappings,
    const std::map<std::string, std::string>& hoi4_state_names_to_vic3_state_names,
    const std::map<std::string, vic3::StateRegion>& vic3_state_regions,
    const mappers::ProvinceMapper& province_mapper,
    const std::map<int, vic3::Country>& vic3_countries,
    const std::map<int, vic3::Character>& vic3_characters,
    const std::map<std::string, hoi4::Country>& hoi4_countries,
    const std::map<int, hoi4::Character>& hoi4_characters,
    const std::map<int, vic3::State>& vic3_states)
{
   Log(LogLevel::Info) << "\tConverting localizations";
   commonItems::LocalizationDatabase country_localizations =
       ConvertCountryLocalizations(vic3_localizations, country_mappings, vic3_countries, vic3_states);
   ConvertFactionLocalizations(hoi4_countries, country_localizations);
   commonItems::LocalizationDatabase state_localizations =
       ConvertStateLocalizations(vic3_localizations, hoi4_state_names_to_vic3_state_names);
   commonItems::LocalizationDatabase victory_point_localizations =
       ConvertVictoryPointLocalizations(vic3_localizations, vic3_state_regions, province_mapper);
   commonItems::LocalizationDatabase character_localizations =
       ConvertCharacterLocalizations(vic3_localizations, vic3_characters);
   commonItems::LocalizationDatabase idea_localizations =
       ConvertIdeaLocalizations(vic3_localizations, hoi4_countries, hoi4_characters);

   return {country_localizations,
       state_localizations,
       victory_point_localizations,
       character_localizations,
       idea_localizations};
}