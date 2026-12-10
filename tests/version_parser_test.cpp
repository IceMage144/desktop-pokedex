// Unit tests for the version parsers, built on GoogleTest. parse_result_names
// is an anonymous-namespace helper in version_parser.cpp, so it is exercised
// through its public wrappers, parse_version_names and
// parse_version_group_names, whose behaviour must be identical (shared
// list-resource shape). The json_utils helpers they build on have their own
// tests in json_utils_test.cpp.
// Build with -DPOKEDEX_BUILD_TESTS=ON and run with:
//   ctest --test-dir build -C Release

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "parse/version_parser.hpp"

namespace
{

/// Representative PokéAPI list-resource response, as returned by both
/// /version and /version-group.
std::string list_response_json()
{
    return R"({
        "count": 3,
        "next": null,
        "previous": null,
        "results": [
            { "name": "red-blue", "url": "https://.../version/1/" },
            { "name": "yellow", "url": "https://.../version/2/" },
            { "name": "gold", "url": "https://.../version/3/" }
        ]
    })";
}

}  // namespace

// --- parse_version_names (shared parse_result_names) -----------------------------

TEST(ParseVersionNames, ParsesResultNamesInResponseOrder)
{
    // Arrange: a list-resource response with red-blue, yellow, gold.
    const std::string json = list_response_json();

    // Act: parse it.
    auto names = pokedex::parse::parse_version_names(json);

    // Assert: all three names survive in order.
    ASSERT_EQ(names.size(), 3u);
    EXPECT_EQ(names[0], "red-blue");
    EXPECT_EQ(names[1], "yellow");
    EXPECT_EQ(names[2], "gold");
}

TEST(ParseVersionNames, EmptyResultsYieldsEmptyVector)
{
    // Arrange: a well-formed response whose "results" is empty.
    const std::string json = R"({ "count": 0, "results": [] })";

    // Act: parse it.
    auto names = pokedex::parse::parse_version_names(json);

    // Assert: no names, no failure.
    EXPECT_TRUE(names.empty());
}

TEST(ParseVersionNames, MissingResultsYieldsEmptyVector)
{
    // Arrange: a valid object without a "results" member.
    const std::string json = R"({ "count": 0 })";

    // Act: parse it.
    auto names = pokedex::parse::parse_version_names(json);

    // Assert: the guard on get_array leaves nothing to collect.
    EXPECT_TRUE(names.empty());
}

TEST(ParseVersionNames, NonArrayResultsYieldsEmptyVector)
{
    // Arrange: "results" present but not an array.
    const std::string json = R"({ "results": { "name": "red" } })";

    // Act: parse it.
    auto names = pokedex::parse::parse_version_names(json);

    // Assert: get_array rejects the wrong type, so nothing is parsed.
    EXPECT_TRUE(names.empty());
}

TEST(ParseVersionNames, EntriesWithoutNameAreSkipped)
{
    // Arrange: entries mixing a usable name, a wrong-typed name, a null, and
    // no name at all.
    const std::string json = R"({
        "results": [
            { "name": "red", "url": "..." },
            { "name": 25 },
            { "name": null },
            { "url": "..." },
            { "name": "blue" }
        ]
    })";

    // Act: parse it.
    auto names = pokedex::parse::parse_version_names(json);

    // Assert: only the valid string names survive, in order.
    ASSERT_EQ(names.size(), 2u);
    EXPECT_EQ(names[0], "red");
    EXPECT_EQ(names[1], "blue");
}

TEST(ParseVersionNames, NonObjectEntriesInsideResultsAreSkipped)
{
    // Arrange: "results" mixing objects with bare strings and arrays.
    const std::string json = R"({
        "results": [ "just-a-string", 42, [1], { "name": "yellow" } ]
    })";

    // Act: parse it.
    auto names = pokedex::parse::parse_version_names(json);

    // Assert: get_string's IsObject guard skips the non-object entries.
    ASSERT_EQ(names.size(), 1u);
    EXPECT_EQ(names[0], "yellow");
}

TEST(ParseVersionNames, RejectsMalformedJson)
{
    // Arrange: a string that is not JSON at all.
    const std::string garbage = "not json";

    // Act: try to parse it.
    auto names = pokedex::parse::parse_version_names(garbage);

    // Assert: parsing degrades to an empty vector.
    EXPECT_TRUE(names.empty());
}

TEST(ParseVersionNames, RejectsValidJsonThatIsNotAnObject)
{
    // Arrange: syntactically valid JSON, but an array rather than an object.
    const std::string array = R"([{ "name": "red" }])";

    // Act: try to parse it.
    auto names = pokedex::parse::parse_version_names(array);

    // Assert: the IsObject guard rejects it.
    EXPECT_TRUE(names.empty());
}

TEST(ParseVersionNames, EmptyStringYieldsEmptyVector)
{
    // Arrange: an empty body, e.g. a truncated HTTP reply.
    const std::string empty;

    // Act: try to parse it.
    auto names = pokedex::parse::parse_version_names(empty);

    // Assert: no crash, no names.
    EXPECT_TRUE(names.empty());
}

TEST(ParseVersionNames, PreservesNonAsciiNames)
{
    // Arrange: a name with non-ASCII characters, as kParseValidateEncodingFlag
    // allows through.
    const std::string json = R"({ "results": [ { "name": "Pokédex" } ] })";

    // Act: parse it.
    auto names = pokedex::parse::parse_version_names(json);

    // Assert: the UTF-8 bytes survive the round trip.
    ASSERT_EQ(names.size(), 1u);
    EXPECT_EQ(names[0], u8"Pok\u00e9dex");
}

// --- parse_version_group_names (same shared helper) ------------------------------

TEST(ParseVersionGroupNames, ParsesResultNamesInResponseOrder)
{
    // Arrange: the same list-resource shape as /version.
    const std::string json = list_response_json();

    // Act: parse it.
    auto names = pokedex::parse::parse_version_group_names(json);

    // Assert: identical behaviour to parse_version_names.
    ASSERT_EQ(names.size(), 3u);
    EXPECT_EQ(names[0], "red-blue");
    EXPECT_EQ(names[1], "yellow");
    EXPECT_EQ(names[2], "gold");
}

TEST(ParseVersionGroupNames, RejectsMalformedJson)
{
    // Arrange: garbage input.
    const std::string garbage = "{ broken";

    // Act: try to parse it.
    auto names = pokedex::parse::parse_version_group_names(garbage);

    // Assert: an empty vector, no crash.
    EXPECT_TRUE(names.empty());
}

TEST(ParseVersionGroupNames, MissingResultsYieldsEmptyVector)
{
    // Arrange: a valid object without "results".
    const std::string json = R"({ "count": 0 })";

    // Act: parse it.
    auto names = pokedex::parse::parse_version_group_names(json);

    // Assert: no names.
    EXPECT_TRUE(names.empty());
}
