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
        "sprites": { "front_default": "https://.../1.png" },
        "moves": [
            { "move": { "name": "tackle" }, "version_group_details": [
                { "level_learned_at": 1, "move_learn_method": { "name": "level-up" },
                  "version_group": { "name": "let-go-go-pikachu" } },
                { "level_learned_at": 1, "move_learn_method": { "name": "level-up" },
                  "version_group": { "name": "sword-shield" } } ] },
            { "move": { "name": "volt-tackle" }, "version_group_details": [
                { "level_learned_at": 0, "move_learn_method": { "name": "machine" },
                  "version_group": { "name": "sword-shield" } } ] }
        ]
    })";

    auto pokemon = pokedex::parse::parse_pokemon(json);
    assert(pokemon.has_value());
    assert(pokemon->id == 1);
    assert(pokemon->name == "bulbasaur");
    assert(pokemon->types.size() == 2 && pokemon->types[0] == "grass");
    assert(pokemon->abilities.size() == 1 && pokemon->abilities[0] == "overgrow");
    assert(pokemon->stats.size() == 2 && pokemon->stats[1].value == 49);
    assert(pokemon->sprite_url == "https://.../1.png");

    // Every version-group/learn-method combination is kept, unfiltered and in
    // response order; MainFrame does the filtering when it draws the table.
    assert(pokemon->moves.size() == 3);
    assert(pokemon->moves[0].name == "tackle" && pokemon->moves[0].version_group == "let-go-go-pikachu");
    assert(pokemon->moves[1].name == "tackle" && pokemon->moves[1].version_group == "sword-shield");
    assert(pokemon->moves[2].name == "volt-tackle" && pokemon->moves[2].learn_method == "machine");
    assert(pokemon->moves[2].level == 0);

    assert(!pokedex::parse::parse_pokemon("not json").has_value());
    assert(!pokedex::parse::parse_pokemon("[]").has_value());

    const std::string moves_json = R"({
        "id": 25,
        "name": "pikachu",
        "moves": [
            { "move": { "name": "thunder-shock" }, "version_group_details": [
                { "level_learned_at": 1, "move_learn_method": { "name": "level-up" },
                  "version_group": { "name": "sword-shield" } },
                { "level_learned_at": 0, "move_learn_method": { "name": "machine" },
                  "version_group": { "name": "sword-shield" } } ] },
            { "move": { "name": "growl" }, "version_group_details": [
                { "level_learned_at": 1, "move_learn_method": { "name": "level-up" },
                  "version_group": { "name": "ultra-sun-ultra-moon" } } ] },
            { "move": { "name": "electro-ball" }, "version_group_details": [
                { "level_learned_at": 4, "move_learn_method": { "name": "level-up" },
                  "version_group": { "name": "sword-shield" } } ] },
            { "move": { "name": "feint" }, "version_group_details": [
                { "level_learned_at": 3, "move_learn_method": { "name": "level-up" },
                  "version_group": { "name": "sword-shield" } },
                { "level_learned_at": 12, "move_learn_method": { "name": "tutor" },
                  "version_group": { "name": "sword-shield" } } ] },
            { "move": { "name": "agility" }, "version_group_details": [
                { "level_learned_at": 26, "move_learn_method": { "name": "level-up" },
                  "version_group": { "name": "sword-shield" } },
                { "level_learned_at": 33, "move_learn_method": { "name": "level-up" },
                  "version_group": { "name": "ultra-sun-ultra-moon" } } ] }
        ]
    })";

    auto parsed = pokedex::parse::parse_pokemon(moves_json);
    assert(parsed.has_value());
    assert(parsed->moves.size() == 8);

    // All eight version-group/learn-method entries survive, in response order:
    // level-up and machine, and moves learned in several version groups.
    assert(parsed->moves[0].name == "thunder-shock" && parsed->moves[0].level == 1 &&
           parsed->moves[0].learn_method == "level-up" &&
           parsed->moves[0].version_group == "sword-shield");
    assert(parsed->moves[1].name == "thunder-shock" && parsed->moves[1].level == 0 &&
           parsed->moves[1].learn_method == "machine");
    assert(parsed->moves[2].name == "growl" && parsed->moves[2].level == 1 &&
           parsed->moves[2].version_group == "ultra-sun-ultra-moon");
    assert(parsed->moves[3].name == "electro-ball" && parsed->moves[3].level == 4);
    assert(parsed->moves[4].name == "feint" && parsed->moves[4].level == 3 &&
           parsed->moves[4].learn_method == "level-up");
    assert(parsed->moves[5].name == "feint" && parsed->moves[5].level == 12 &&
           parsed->moves[5].learn_method == "tutor");
    assert(parsed->moves[6].name == "agility" && parsed->moves[6].level == 26 &&
           parsed->moves[6].version_group == "sword-shield");
    assert(parsed->moves[7].name == "agility" && parsed->moves[7].level == 33 &&
           parsed->moves[7].version_group == "ultra-sun-ultra-moon");

    // A response without the "moves" member parses fine and yields no moves.
    auto no_moves = pokedex::parse::parse_pokemon(R"({ "id": 25, "name": "pikachu" })");
    assert(no_moves.has_value() && no_moves->moves.empty());

    return 0;
}
