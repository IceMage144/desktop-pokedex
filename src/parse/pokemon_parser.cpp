#include "parse/pokemon_parser.hpp"

#include <rapidjson/document.h>

namespace pokedex::parse
{

namespace
{

std::string name_after_slash(const rapidjson::Value& named_entry)
{
    // PokéAPI names are objects like { "name": "bulbasaur", "url": "..." }.
    if (named_entry.HasMember("name") && named_entry["name"].IsString())
    {
        return named_entry["name"].GetString();
    }
    return {};
}

}  // namespace

std::optional<model::Pokemon> parse_pokemon(const std::string& json)
{
    rapidjson::Document doc;
    doc.Parse<rapidjson::kParseValidateEncodingFlag>(json.c_str());
    if (doc.HasParseError() || !doc.IsObject())
    {
        return std::nullopt;
    }

    model::Pokemon p;
    if (doc.HasMember("id") && doc["id"].IsInt())
    {
        p.id = doc["id"].GetInt();
    }
    if (doc.HasMember("name") && doc["name"].IsString())
    {
        p.name = doc["name"].GetString();
    }
    if (doc.HasMember("height") && doc["height"].IsInt())
    {
        p.height = doc["height"].GetInt();
    }
    if (doc.HasMember("weight") && doc["weight"].IsInt())
    {
        p.weight = doc["weight"].GetInt();
    }

    if (doc.HasMember("types") && doc["types"].IsArray())
    {
        for (const auto& t : doc["types"].GetArray())
        {
            if (t.HasMember("type"))
            {
                p.types.push_back(name_after_slash(t["type"]));
            }
        }
    }

    if (doc.HasMember("abilities") && doc["abilities"].IsArray())
    {
        for (const auto& a : doc["abilities"].GetArray())
        {
            if (a.HasMember("ability"))
            {
                p.abilities.push_back(name_after_slash(a["ability"]));
            }
        }
    }

    if (doc.HasMember("stats") && doc["stats"].IsArray())
    {
        for (const auto& s : doc["stats"].GetArray())
        {
            model::Stat stat;
            if (s.HasMember("base_stat") && s["base_stat"].IsInt())
            {
                stat.value = s["base_stat"].GetInt();
            }
            if (s.HasMember("stat"))
            {
                stat.name = name_after_slash(s["stat"]);
            }
            p.stats.push_back(std::move(stat));
        }
    }

    if (doc.HasMember("sprites") && doc["sprites"].IsObject())
    {
        const auto& sprites = doc["sprites"];
        if (sprites.HasMember("front_default") && sprites["front_default"].IsString())
        {
            p.sprite_url = sprites["front_default"].GetString();
        }
    }

    return p;
}

}  // namespace pokedex::parse
