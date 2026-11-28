#include <utility>
#include <rapidjson/document.h>

#include "parse/json_utils.hpp"
#include "parse/version_parser.hpp"

namespace pokedex::parse
{

namespace
{

/// Shared implementation for the list-resource endpoints whose "results"
/// entries carry a "name" field (e.g. /version, /version-group).
std::vector<std::string> parse_result_names(const std::string& json)
{
    std::vector<std::string> names;

    rapidjson::Document doc;
    doc.Parse<rapidjson::kParseValidateEncodingFlag>(json.c_str());
    if (doc.HasParseError() || !doc.IsObject())
    {
        return names;
    }

    if (const auto* results = get_array(doc, "results"))
    {
        for (const auto& entry : results->GetArray())
        {
            if (auto name = get_string(entry, "name"))
            {
                names.push_back(std::move(*name));
            }
        }
    }

    return names;
}

}  // namespace

std::vector<std::string> parse_version_names(const std::string& json)
{
    return parse_result_names(json);
}

std::vector<std::string> parse_version_group_names(const std::string& json)
{
    return parse_result_names(json);
}

}  // namespace pokedex::parse
