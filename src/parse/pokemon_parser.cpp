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

    model::Pokemon p;
    if (auto id = get_int(doc, "id"))
    {
        p.id = *id;
    }
    if (auto name = get_string(doc, "name"))
    {
        p.name = std::move(*name);
    }
    if (auto height = get_int(doc, "height"))
    {
        p.height = *height;
    }
    if (auto weight = get_int(doc, "weight"))
    {
        p.weight = *weight;
    }

    if (const auto* types = get_array(doc, "types"))
    {
        for (const auto& t : types->GetArray())
        {
            if (auto name = get_string(get_object(t, "type"), "name"))
            {
                p.types.push_back(std::move(*name));
            }
        }
    }

    if (const auto* abilities = get_array(doc, "abilities"))
    {
        for (const auto& a : abilities->GetArray())
        {
            if (auto name = get_string(get_object(a, "ability"), "name"))
            {
                p.abilities.push_back(std::move(*name));
            }
        }
    }

    if (const auto* stats = get_array(doc, "stats"))
    {
        for (const auto& s : stats->GetArray())
        {
            model::Stat stat;
            if (auto base_stat = get_int(s, "base_stat"))
            {
                stat.value = *base_stat;
            }
            if (auto name = get_string(get_object(s, "stat"), "name"))
            {
                stat.name = std::move(*name);
            }
            p.stats.push_back(std::move(stat));
        }
    }

    if (const auto* sprites = get_object(doc, "sprites"))
    {
        if (auto url = get_string(*sprites, "front_default"))
        {
            p.sprite_url = std::move(*url);
        }
    }

    return p;
}

}  // namespace pokedex::parse
