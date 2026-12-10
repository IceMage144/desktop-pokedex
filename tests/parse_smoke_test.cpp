// Unit tests for pokedex::parse::parse_pokemon, built on GoogleTest.
// Build with -DPOKEDEX_BUILD_TESTS=ON and run with:
//   ctest --test-dir build -C Release
// Each test exercises one behaviour of one field.

#include <string>

#include <gtest/gtest.h>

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

}  // namespace

// --- Scalar and list fields --------------------------------------------------

TEST(ParsePokemon, FullResponseParsesSuccessfully)
{
    // Arrange: a valid, complete PokéAPI object.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: parsing succeeded.
    ASSERT_TRUE(pokemon.has_value());
}

TEST(ParsePokemon, ParsesIdFromFullResponse)
{
    // Arrange: full response with id 1.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: the id matches.
    ASSERT_TRUE(pokemon.has_value());
    EXPECT_EQ(pokemon->id, 1);
}

TEST(ParsePokemon, ParsesNameFromFullResponse)
{
    // Arrange: full response with name "bulbasaur".
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: the name matches.
    ASSERT_TRUE(pokemon.has_value());
    EXPECT_EQ(pokemon->name, "bulbasaur");
}

TEST(ParsePokemon, ParsesHeightInDecimetres)
{
    // Arrange: full response with height 7.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: the height in decimetres matches.
    ASSERT_TRUE(pokemon.has_value());
    EXPECT_EQ(pokemon->height, 7);
}

TEST(ParsePokemon, ParsesWeightInHectograms)
{
    // Arrange: full response with weight 69.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: the weight in hectograms matches.
    ASSERT_TRUE(pokemon.has_value());
    EXPECT_EQ(pokemon->weight, 69);
}

TEST(ParsePokemon, ParsesTypeNamesInResponseOrder)
{
    // Arrange: full response with types grass, poison.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: both type names survive, in response order.
    ASSERT_TRUE(pokemon.has_value());
    ASSERT_EQ(pokemon->types.size(), 2u);
    EXPECT_EQ(pokemon->types[0], "grass");
    EXPECT_EQ(pokemon->types[1], "poison");
}

TEST(ParsePokemon, ParsesAbilityNames)
{
    // Arrange: full response with one ability.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: the ability name survives.
    ASSERT_TRUE(pokemon.has_value());
    ASSERT_EQ(pokemon->abilities.size(), 1u);
    EXPECT_EQ(pokemon->abilities[0], "overgrow");
}

TEST(ParsePokemon, ParsesStatValuesInResponseOrder)
{
    // Arrange: full response with stats hp=45, attack=49.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: base_stat values land in Stat::value, in order.
    ASSERT_TRUE(pokemon.has_value());
    ASSERT_EQ(pokemon->stats.size(), 2u);
    EXPECT_EQ(pokemon->stats[0].value, 45);
    EXPECT_EQ(pokemon->stats[1].value, 49);
}

TEST(ParsePokemon, ParsesStatNamesInResponseOrder)
{
    // Arrange: full response with stats hp, attack.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: stat names survive, in order.
    ASSERT_TRUE(pokemon.has_value());
    ASSERT_EQ(pokemon->stats.size(), 2u);
    EXPECT_EQ(pokemon->stats[0].name, "hp");
    EXPECT_EQ(pokemon->stats[1].name, "attack");
}

TEST(ParsePokemon, ParsesSpriteUrlFromFrontDefault)
{
    // Arrange: full response whose sprites.front_default is set.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: sprite_url holds front_default.
    ASSERT_TRUE(pokemon.has_value());
    EXPECT_EQ(pokemon->sprite_url, "https://.../1.png");
}

TEST(ParsePokemon, MissingFieldsFallBackToDefaults)
{
    // Arrange: an object with only id and name.
    const std::string minimal = R"({ "id": 25, "name": "pikachu" })";

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(minimal);

    // Assert: every absent field keeps its model default instead of failing.
    ASSERT_TRUE(pokemon.has_value());
    EXPECT_EQ(pokemon->height, 0);
    EXPECT_EQ(pokemon->weight, 0);
    EXPECT_TRUE(pokemon->types.empty());
    EXPECT_TRUE(pokemon->abilities.empty());
    EXPECT_TRUE(pokemon->stats.empty());
    EXPECT_TRUE(pokemon->moves.empty());
    EXPECT_TRUE(pokemon->sprite_url.empty());
}

// --- Moves -------------------------------------------------------------------

TEST(ParsePokemonMoves, KeepsEveryMoveEntryUnfiltered)
{
    // Arrange: full response where tackle has two version-group details and
    // volt-tackle one.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: one model::Move per version-group/learn-method combination.
    ASSERT_TRUE(pokemon.has_value());
    EXPECT_EQ(pokemon->moves.size(), 3u);
}

TEST(ParsePokemonMoves, KeepsMoveNameAndFirstVersionGroup)
{
    // Arrange: full response whose first detail is tackle in let-go-go-pikachu.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: the flattened entry carries the move's name and the detail's
    // version group.
    ASSERT_TRUE(pokemon.has_value());
    ASSERT_FALSE(pokemon->moves.empty());
    EXPECT_EQ(pokemon->moves[0].name, "tackle");
    EXPECT_EQ(pokemon->moves[0].version_group, "let-go-go-pikachu");
}

TEST(ParsePokemonMoves, SecondVersionGroupDetailBecomesItsOwnEntry)
{
    // Arrange: full response where tackle is also listed for sword-shield.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: the duplicate move reappears as a separate entry with the
    // second version group, keeping response order.
    ASSERT_TRUE(pokemon.has_value());
    ASSERT_GT(pokemon->moves.size(), 1u);
    EXPECT_EQ(pokemon->moves[1].name, "tackle");
    EXPECT_EQ(pokemon->moves[1].version_group, "sword-shield");
}

TEST(ParsePokemonMoves, KeepsLearnMethod)
{
    // Arrange: full response whose volt-tackle detail was learned by machine.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: the learn method survives.
    ASSERT_TRUE(pokemon.has_value());
    ASSERT_GT(pokemon->moves.size(), 2u);
    EXPECT_EQ(pokemon->moves[2].name, "volt-tackle");
    EXPECT_EQ(pokemon->moves[2].learn_method, "machine");
}

TEST(ParsePokemonMoves, LevelUpMoveKeepsLearnedLevel)
{
    // Arrange: full response where tackle is learned at level 1.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: level_learned_at lands in Move::level.
    ASSERT_TRUE(pokemon.has_value());
    ASSERT_FALSE(pokemon->moves.empty());
    EXPECT_EQ(pokemon->moves[0].level, 1);
}

TEST(ParsePokemonMoves, MachineMoveKeepsZeroLevel)
{
    // Arrange: full response whose volt-tackle detail has level_learned_at 0.
    const std::string json = full_response_json();

    // Act: parse it.
    auto pokemon = pokedex::parse::parse_pokemon(json);

    // Assert: machine-learned moves keep level 0.
    ASSERT_TRUE(pokemon.has_value());
    ASSERT_GT(pokemon->moves.size(), 2u);
    EXPECT_EQ(pokemon->moves[2].level, 0);
}

TEST(ParsePokemonMoves, MoveWithoutVersionGroupDetailsIsSkipped)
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
    ASSERT_TRUE(pokemon.has_value());
    ASSERT_EQ(pokemon->moves.size(), 1u);
    EXPECT_EQ(pokemon->moves[0].name, "tackle");
}

TEST(ParsePokemonMoves, MoveLearnedBySeveralMethodsYieldsOneEntryPerMethod)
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
    ASSERT_TRUE(pokemon.has_value());
    ASSERT_EQ(pokemon->moves.size(), 2u);
    EXPECT_EQ(pokemon->moves[0].learn_method, "level-up");
    EXPECT_EQ(pokemon->moves[1].learn_method, "machine");
}

TEST(ParsePokemonMoves, MoveLearnedInSeveralVersionGroupsKeepsBothEntries)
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
    ASSERT_TRUE(pokemon.has_value());
    ASSERT_EQ(pokemon->moves.size(), 2u);
    EXPECT_EQ(pokemon->moves[0].version_group, "sword-shield");
    EXPECT_EQ(pokemon->moves[0].level, 26);
    EXPECT_EQ(pokemon->moves[1].version_group, "ultra-sun-ultra-moon");
    EXPECT_EQ(pokemon->moves[1].level, 33);
}

// --- Invalid input -----------------------------------------------------------

TEST(ParsePokemonInvalidInput, RejectsMalformedJson)
{
    // Arrange: a string that is not JSON at all.
    const std::string garbage = "not json";

    // Act: try to parse it.
    auto pokemon = pokedex::parse::parse_pokemon(garbage);

    // Assert: parsing reports failure.
    EXPECT_FALSE(pokemon.has_value());
}

TEST(ParsePokemonInvalidInput, RejectsValidJsonThatIsNotAnObject)
{
    // Arrange: syntactically valid JSON, but an array rather than an object.
    const std::string array = "[]";

    // Act: try to parse it.
    auto pokemon = pokedex::parse::parse_pokemon(array);

    // Assert: parsing reports failure.
    EXPECT_FALSE(pokemon.has_value());
}

