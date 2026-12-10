// Focused tests for pokedex::parse::parse_pokemon (bare cpp asserts, no
// external test framework). Build with -DPOKEDEX_BUILD_TESTS=ON and run the
// parse_smoke_test binary. Each test exercises one behaviour of one field.

#include <cassert>
#include <string>

#include "parse/pokemon_parser.hpp"

namespace
{

/// Representative PokéAPI response covering every field parse_pokemon reads.
std::string full_response_json()
{
    return R"({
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
}

void test_full_response_parses_successfully()
{
    // Arrange: a valid, complete PokéAPI object.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: parsing succeeded.
    assert(pokemon.has_value());
}

void test_parses_id()
{
    // Arrange: full response with id 1.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: the id matches.
    assert(pokemon.has_value());
    assert(pokemon->id == 1);
}

void test_parses_name()
{
    // Arrange: full response with name "bulbasaur".
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: the name matches.
    assert(pokemon.has_value());
    assert(pokemon->name == "bulbasaur");
}

void test_parses_height()
{
    // Arrange: full response with height 7.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: the height in decimetres matches.
    assert(pokemon.has_value());
    assert(pokemon->height == 7);
}

void test_parses_weight()
{
    // Arrange: full response with weight 69.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: the weight in hectograms matches.
    assert(pokemon.has_value());
    assert(pokemon->weight == 69);
}

void test_parses_type_names_in_response_order()
{
    // Arrange: full response with types grass, poison.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: both type names survive, in response order.
    assert(pokemon.has_value());
    assert(pokemon->types.size() == 2 && pokemon->types[0] == "grass" &&
           pokemon->types[1] == "poison");
}

void test_parses_ability_names()
{
    // Arrange: full response with one ability.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: the ability name survives.
    assert(pokemon.has_value());
    assert(pokemon->abilities.size() == 1 && pokemon->abilities[0] == "overgrow");
}

void test_parses_stat_values_in_response_order()
{
    // Arrange: full response with stats hp=45, attack=49.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: base_stat values land in Stat::value, in order.
    assert(pokemon.has_value());
    assert(pokemon->stats.size() == 2 && pokemon->stats[0].value == 45 &&
           pokemon->stats[1].value == 49);
}

void test_parses_stat_names_in_response_order()
{
    // Arrange: full response with stats hp, attack.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: stat names survive, in order.
    assert(pokemon.has_value());
    assert(pokemon->stats.size() == 2 && pokemon->stats[0].name == "hp" &&
           pokemon->stats[1].name == "attack");
}

void test_parses_sprite_url_from_front_default()
{
    // Arrange: full response whose sprites.front_default is set.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: sprite_url holds front_default.
    assert(pokemon.has_value());
    assert(pokemon->sprite_url == "https://.../1.png");
}

void test_keeps_every_move_entry_unfiltered()
{
    // Arrange: full response where tackle has two version-group details and
    // volt-tackle one.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: one model::Move per version-group/learn-method combination.
    assert(pokemon.has_value());
    assert(pokemon->moves.size() == 3);
}

void test_move_entry_keeps_name_and_first_version_group()
{
    // Arrange: full response whose first detail is tackle in let-go-go-pikachu.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: the flattened entry carries the move's name and the detail's
    // version group.
    assert(pokemon.has_value());
    assert(pokemon->moves[0].name == "tackle" &&
           pokemon->moves[0].version_group == "let-go-go-pikachu");
}

void test_second_version_group_detail_becomes_its_own_entry()
{
    // Arrange: full response where tackle is also listed for sword-shield.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: the duplicate move reappears as a separate entry with the
    // second version group, keeping response order.
    assert(pokemon.has_value());
    assert(pokemon->moves[1].name == "tackle" &&
           pokemon->moves[1].version_group == "sword-shield");
}

void test_move_entry_keeps_learn_method()
{
    // Arrange: full response whose volt-tackle detail was learned by machine.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: the learn method survives.
    assert(pokemon.has_value());
    assert(pokemon->moves[2].name == "volt-tackle" &&
           pokemon->moves[2].learn_method == "machine");
}

void test_level_up_move_keeps_learned_level()
{
    // Arrange: full response where tackle is learned at level 1.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: level_learned_at lands in Move::level.
    assert(pokemon.has_value());
    assert(pokemon->moves[0].level == 1);
}

void test_machine_move_keeps_zero_level()
{
    // Arrange: full response whose volt-tackle detail has level_learned_at 0.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: machine-learned moves keep level 0.
    assert(pokemon.has_value());
    assert(pokemon->moves[2].level == 0);
}

void test_rejects_malformed_json()
{
    // Arrange: a string that is not JSON at all.
    const std::string garbage = "not json";

    // Act: try to parse it.
    auto pokemon = pokedex::parse::parse_pokemon(garbage);

    // Assert: parsing reports failure.
    assert(!pokemon.has_value());
}

void test_rejects_valid_json_that_is_not_an_object()
{
    // Arrange: syntactically valid JSON, but an array rather than an object.
    const std::string array = "[]";

    // Act: try to parse it.
    auto pokemon = pokedex::parse::parse_pokemon(array);

    // Assert: parsing reports failure.
    assert(!pokemon.has_value());
}

void test_missing_fields_fall_back_to_defaults()
{
    // Arrange: an object with only id and name.
    const std::string minimal = R"({ "id": 25, "name": "pikachu" })";

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(minimal);

    // Assert: every absent field keeps its model default instead of failing.
    assert(pokemon.has_value());
    assert(pokemon->height == 0 && pokemon->weight == 0 &&
           pokemon->types.empty() && pokemon->abilities.empty() &&
           pokemon->stats.empty() && pokemon->moves.empty() &&
           pokemon->sprite_url.empty());
}

void test_move_without_version_group_details_is_skipped()
{
    // Arrange: one move lacking version_group_details, one complete move.
    const std::string json = R"({
        "id": 1,
        "name": "bulbasaur",
        "moves": [
            { "move": { "name": "broken-entry" } },
            { "move": { "name": "tackle" }, "version_group_details": [
                { "level_learned_at": 1, "move_learn_method": { "name": "level-up" },
                  "version_group": { "name": "sword-shield" } } ] }
        ]
    })";

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: only the complete move is kept.
    assert(pokemon.has_value());
    assert(pokemon->moves.size() == 1 && pokemon->moves[0].name == "tackle");
}

void test_move_learned_by_several_methods_yields_one_entry_per_method()
{
    // Arrange: thunder-shock learned both by level-up and by machine in the
    // same version group.
    const std::string json = R"({
        "id": 25,
        "name": "pikachu",
        "moves": [
            { "move": { "name": "thunder-shock" }, "version_group_details": [
                { "level_learned_at": 1, "move_learn_method": { "name": "level-up" },
                  "version_group": { "name": "sword-shield" } },
                { "level_learned_at": 0, "move_learn_method": { "name": "machine" },
                  "version_group": { "name": "sword-shield" } } ] }
        ]
    })";

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: both learn methods produce separate entries, in response order.
    assert(pokemon.has_value());
    assert(pokemon->moves.size() == 2 &&
           pokemon->moves[0].learn_method == "level-up" &&
           pokemon->moves[1].learn_method == "machine");
}

void test_move_learned_in_several_version_groups_keeps_both_groups()
{
    // Arrange: agility learned by level-up in two different version groups.
    const std::string json = R"({
        "id": 25,
        "name": "pikachu",
        "moves": [
            { "move": { "name": "agility" }, "version_group_details": [
                { "level_learned_at": 26, "move_learn_method": { "name": "level-up" },
                  "version_group": { "name": "sword-shield" } },
                { "level_learned_at": 33, "move_learn_method": { "name": "level-up" },
                  "version_group": { "name": "ultra-sun-ultra-moon" } } ] }
        ]
    })";

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: each version group keeps its own level and group name.
    assert(pokemon.has_value());
    assert(pokemon->moves.size() == 2 &&
           pokemon->moves[0].version_group == "sword-shield" &&
           pokemon->moves[0].level == 26 &&
           pokemon->moves[1].version_group == "ultra-sun-ultra-moon" &&
           pokemon->moves[1].level == 33);
}

}  // namespace

int main()
{
    test_full_response_parses_successfully();
    test_parses_id();
    test_parses_name();
    test_parses_height();
    test_parses_weight();
    test_parses_type_names_in_response_order();
    test_parses_ability_names();
    test_parses_stat_values_in_response_order();
    test_parses_stat_names_in_response_order();
    test_parses_sprite_url_from_front_default();
    test_keeps_every_move_entry_unfiltered();
    test_move_entry_keeps_name_and_first_version_group();
    test_second_version_group_detail_becomes_its_own_entry();
    test_move_entry_keeps_learn_method();
    test_level_up_move_keeps_learned_level();
    test_machine_move_keeps_zero_level();
    test_rejects_malformed_json();
    test_rejects_valid_json_that_is_not_an_object();
    test_missing_fields_fall_back_to_defaults();
    test_move_without_version_group_details_is_skipped();
    test_move_learned_by_several_methods_yields_one_entry_per_method();
    test_move_learned_in_several_version_groups_keeps_both_groups();

    return 0;
}
