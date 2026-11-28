#pragma once

#include <string>
#include <vector>

namespace pokedex::parse
{

/// Parse a PokéAPI v2 list-resource JSON (e.g. /version?limit=1000) and
/// return the "results" entries' names in order. Returns an empty vector
/// on malformed or non-object input.
std::vector<std::string> parse_version_names(const std::string& json);

/// Parse the /version-group?limit=1000 list-resource JSON. The response has
/// the same list-resource shape as /version, so this returns the "results"
/// entries' names in order (e.g. "red-blue", "sword"). Returns an empty
/// vector on malformed or non-object input.
std::vector<std::string> parse_version_group_names(const std::string& json);

}  // namespace pokedex::parse
