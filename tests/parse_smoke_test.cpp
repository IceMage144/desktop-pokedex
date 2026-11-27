// Minimal smoke test for the RapidJSON parser (no external test framework).
// Build with -DPOKEDEX_BUILD_TESTS=ON and run the parse_smoke_test binary.

#include <cassert>
#include <string>

#include "parse/pokemon_parser.hpp"

int main()
{
    const std::string json = R"({
        "id": 1,
        "name": "bulbasaur",
        "height": 7,
        "weight": 69,
        "types": [
            { "slot": 1, "type": { "name": "grass", "url": "..." } },
            { "slot": 2, "type": { "name": "poison", "url": "..." } }
        ],
        "abilities": [
            { "ability": { "name": "overgrow" }, "is_hidden": false }
        ],
        "stats": [
            { "base_stat": 45, "stat": { "name": "hp" } },
            { "base_stat": 49, "stat": { "name": "attack" } }
        ],
        "sprites": { "front_default": "https://.../1.png" }
    })";

    auto pokemon = pokedex::parse::parse_pokemon(json);
    assert(pokemon.has_value());
    assert(pokemon->id == 1);
    assert(pokemon->name == "bulbasaur");
    assert(pokemon->types.size() == 2 && pokemon->types[0] == "grass");
    assert(pokemon->abilities.size() == 1 && pokemon->abilities[0] == "overgrow");
    assert(pokemon->stats.size() == 2 && pokemon->stats[1].value == 49);
    assert(pokemon->sprite_url == "https://.../1.png");

    assert(!pokedex::parse::parse_pokemon("not json").has_value());
    assert(!pokedex::parse::parse_pokemon("[]").has_value());

    return 0;
}
