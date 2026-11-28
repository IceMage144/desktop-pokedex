#include <utility>
#include <rapidjson/document.h>

#include "parse/json_utils.hpp"
#include "parse/pokemon_parser.hpp"

namespace pokedex::parse
{

std::optional<model::Pokemon> parse_pokemon(const std::string& json)
{
    rapidjson::Document doc;
    doc.Parse<rapidjson::kParseValidateEncodingFlag>(json.c_str());
    if (doc.HasParseError() || !doc.IsObject())
    {
        return std::nullopt;
    }

    model::Pokemon pokemon;
    if (auto id = get_int(doc, "id"))
    {
        pokemon.id = *id;
    }
    if (auto name = get_string(doc, "name"))
    {
        pokemon.name = std::move(*name);
    }
    if (auto height = get_int(doc, "height"))
    {
        pokemon.height = *height;
    }
    if (auto weight = get_int(doc, "weight"))
    {
        pokemon.weight = *weight;
    }

    if (const auto* types = get_array(doc, "types"))
    {
        for (const auto& type_entry : types->GetArray())
        {
            if (auto type_name = get_string(get_object(type_entry, "type"), "name"))
            {
                pokemon.types.push_back(std::move(*type_name));
            }
        }
    }

    if (const auto* abilities = get_array(doc, "abilities"))
    {
        for (const auto& ability_entry : abilities->GetArray())
        {
            if (auto ability_name = get_string(get_object(ability_entry, "ability"), "name"))
            {
                pokemon.abilities.push_back(std::move(*ability_name));
            }
        }
    }

    if (const auto* stats = get_array(doc, "stats"))
    {
        for (const auto& stat_entry : stats->GetArray())
        {
            model::Stat stat;
            if (auto base_stat = get_int(stat_entry, "base_stat"))
            {
                stat.value = *base_stat;
            }
            if (auto stat_name = get_string(get_object(stat_entry, "stat"), "name"))
            {
                stat.name = std::move(*stat_name);
            }
            pokemon.stats.push_back(std::move(stat));
        }
    }

    if (const auto* moves = get_array(doc, "moves"))
    {
        for (const auto& move_entry : moves->GetArray())
        {
            auto move_name = get_string(get_object(move_entry, "move"), "name");
            const auto* details = get_array(move_entry, "version_group_details");
            if (!move_name || !details)
            {
                continue;
            }

            // One model::Move per version-group/learn-method combination; all
            // of them are kept so the UI can filter without re-parsing.
            for (const auto& detail : details->GetArray())
            {
                model::Move move;
                move.name = *move_name;
                if (auto group = get_string(get_object(detail, "version_group"), "name"))
                {
                    move.version_group = std::move(*group);
                }
                if (auto method = get_string(get_object(detail, "move_learn_method"), "name"))
                {
                    move.learn_method = std::move(*method);
                }
                if (auto level = get_int(detail, "level_learned_at"))
                {
                    move.level = *level;
                }
                pokemon.moves.push_back(std::move(move));
            }
        }
    }

    if (const auto* sprites = get_object(doc, "sprites"))
    {
        if (auto url = get_string(*sprites, "front_default"))
        {
            pokemon.sprite_url = std::move(*url);
        }
    }

    return pokemon;
}

}  // namespace pokedex::parse
