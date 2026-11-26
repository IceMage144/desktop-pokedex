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

    auto p = pokedex::parse::parse_pokemon(json);
    assert(p.has_value());
    assert(p->id == 1);
    assert(p->name == "bulbasaur");
    assert(p->types.size() == 2 && p->types[0] == "grass");
    assert(p->abilities.size() == 1 && p->abilities[0] == "overgrow");
    assert(p->stats.size() == 2 && p->stats[1].value == 49);
    assert(p->sprite_url == "https://.../1.png");

    assert(!pokedex::parse::parse_pokemon("not json").has_value());
    assert(!pokedex::parse::parse_pokemon("[]").has_value());

    return 0;
}
