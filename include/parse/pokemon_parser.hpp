#pragma once

#include <optional>
#include <string>

#include "model/pokemon.hpp"

namespace pokedex::parse
{

/// Parse a PokéAPI v2 Pokémon resource JSON into a model::Pokemon.
/// Returns std::nullopt on malformed or non-object input.
std::optional<model::Pokemon> parse_pokemon(const std::string& json);

}  // namespace pokedex::parse
