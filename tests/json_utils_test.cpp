// Unit tests for pokedex::parse::json_utils, built on GoogleTest. All files
// under tests/ are compiled into the single pokedex_tests binary (see
// CMakeLists.txt).
// Build with -DPOKEDEX_BUILD_TESTS=ON and run with:
//   ctest --test-dir build -C Release

#include <string>

#include <gtest/gtest.h>

#include <rapidjson/document.h>

#include "parse/json_utils.hpp"

namespace
{

using pokedex::parse::get_array;
using pokedex::parse::get_int;
using pokedex::parse::get_object;
using pokedex::parse::get_string;

/// Parse a JSON string into a document kept alive for the assertions below.
rapidjson::Document parse_doc(const std::string& json)
{
    rapidjson::Document doc;
    doc.Parse<rapidjson::kParseValidateEncodingFlag>(json.c_str());
    return doc;
}

}  // namespace

// --- find -----------------------------------------------------------------

TEST(JsonUtilsFind, ReturnsMemberValue)
{
    // Arrange: an object with an "id" member.
    const auto doc = parse_doc(R"({ "id": 1 })");

    // Act: look it up.
    const auto* value = pokedex::parse::find(doc, "id");

    // Assert: the member is found.
    ASSERT_NE(value, nullptr);
    EXPECT_TRUE(value->IsInt());
    EXPECT_EQ(value->GetInt(), 1);
}

TEST(JsonUtilsFind, MissingKeyReturnsNullptr)
{
    // Arrange: an object without the requested key.
    const auto doc = parse_doc(R"({ "id": 1 })");

    // Act: look up a key the object does not have.
    const auto* value = pokedex::parse::find(doc, "nope");

    // Assert: the lookup reports absence.
    EXPECT_EQ(value, nullptr);
}

TEST(JsonUtilsFind, NonObjectInputReturnsNullptr)
{
    // Arrange: a JSON array instead of an object.
    const auto doc = parse_doc("[1, 2, 3]");

    // Act: try to search it.
    const auto* value = pokedex::parse::find(doc, "id");

    // Assert: find refuses to search non-objects.
    EXPECT_EQ(value, nullptr);
}

TEST(JsonUtilsFind, NullMemberIsFoundWithoutTypeCheck)
{
    // Arrange: a member whose value is JSON null.
    const auto doc = parse_doc(R"({ "next": null })");

    // Act: look it up.
    const auto* value = pokedex::parse::find(doc, "next");

    // Assert: find is type-agnostic, so the null member is returned.
    ASSERT_NE(value, nullptr);
    EXPECT_TRUE(value->IsNull());
}

// --- get_array --------------------------------------------------------------

TEST(JsonUtilsGetArray, ReturnsArrayMember)
{
    // Arrange: an object with a "results" array.
    const auto doc = parse_doc(R"({ "results": [ { "name": "a" } ] })");

    // Act: look it up as an array.
    const auto* value = get_array(doc, "results");

    // Assert: the array is found.
    ASSERT_NE(value, nullptr);
    ASSERT_TRUE(value->IsArray());
    EXPECT_EQ(value->GetArray().Size(), 1u);
}

TEST(JsonUtilsGetArray, RejectsNonArrayMember)
{
    // Arrange: "results" exists but is a string.
    const auto doc = parse_doc(R"({ "results": "oops" })");

    // Act: look it up as an array.
    const auto* value = get_array(doc, "results");

    // Assert: the wrong type is rejected.
    EXPECT_EQ(value, nullptr);
}

TEST(JsonUtilsGetArray, MissingKeyReturnsNullptr)
{
    // Arrange: an object without "results".
    const auto doc = parse_doc(R"({ "count": 3 })");

    // Act: look it up as an array.
    const auto* value = get_array(doc, "results");

    // Assert: the lookup reports absence.
    EXPECT_EQ(value, nullptr);
}

// --- get_object ---------------------------------------------------------------

TEST(JsonUtilsGetObject, ReturnsObjectMember)
{
    // Arrange: an object with a nested "type" object.
    const auto doc = parse_doc(R"({ "type": { "name": "grass" } })");

    // Act: look it up as an object.
    const auto* value = get_object(doc, "type");

    // Assert: the nested object is found.
    ASSERT_NE(value, nullptr);
    EXPECT_TRUE(value->IsObject());
}

TEST(JsonUtilsGetObject, RejectsNonObjectMember)
{
    // Arrange: "type" exists but is an array.
    const auto doc = parse_doc(R"({ "type": [ "grass" ] })");

    // Act: look it up as an object.
    const auto* value = get_object(doc, "type");

    // Assert: the wrong type is rejected.
    EXPECT_EQ(value, nullptr);
}

TEST(JsonUtilsGetObject, MissingKeyReturnsNullptr)
{
    // Arrange: an object without "type".
    const auto doc = parse_doc("{}");

    // Act: look it up as an object.
    const auto* value = get_object(doc, "type");

    // Assert: the lookup reports absence.
    EXPECT_EQ(value, nullptr);
}

// --- get_int ------------------------------------------------------------------

TEST(JsonUtilsGetInt, ReturnsIntMember)
{
    // Arrange: an object with an int member.
    const auto doc = parse_doc(R"({ "id": 42 })");

    // Act: look it up as an int.
    auto id = get_int(doc, "id");

    // Assert: the value is returned.
    ASSERT_TRUE(id.has_value());
    EXPECT_EQ(*id, 42);
}

TEST(JsonUtilsGetInt, RejectsNonIntMember)
{
    // Arrange: "id" exists but is a string.
    const auto doc = parse_doc(R"({ "id": "42" })");

    // Act: look it up as an int.
    auto id = get_int(doc, "id");

    // Assert: the wrong type yields nullopt.
    EXPECT_FALSE(id.has_value());
}

TEST(JsonUtilsGetInt, RejectsFloatThatFitsInt)
{
    // Arrange: a JSON number written with a fractional part.
    const auto doc = parse_doc(R"({ "id": 42.0 })");

    // Act: look it up as an int.
    auto id = get_int(doc, "id");

    // Assert: RapidJSON keeps it as a double, IsInt() is false.
    EXPECT_FALSE(id.has_value());
}

TEST(JsonUtilsGetInt, MissingKeyReturnsNullopt)
{
    // Arrange: an object without "id".
    const auto doc = parse_doc("{}");

    // Act: look it up as an int.
    auto id = get_int(doc, "id");

    // Assert: the lookup reports absence.
    EXPECT_FALSE(id.has_value());
}

// --- get_string -----------------------------------------------------------------

TEST(JsonUtilsGetString, ReturnsStringMember)
{
    // Arrange: an object with a string member.
    const auto doc = parse_doc(R"({ "name": "bulbasaur" })");

    // Act: look it up as a string.
    auto name = get_string(doc, "name");

    // Assert: the value is returned.
    ASSERT_TRUE(name.has_value());
    EXPECT_EQ(*name, "bulbasaur");
}

TEST(JsonUtilsGetString, PreservesNonAsciiUtf8)
{
    // Arrange: a string member with an accent, encoded as UTF-8 ("Pokédex").
    const auto doc = parse_doc(R"({ "name": "Pokédex" })");

    // Act: look it up as a string.
    auto name = get_string(doc, "name");

    // Assert: bytes survive intact, GetStringLength() is honored.
    ASSERT_TRUE(name.has_value());
    EXPECT_EQ(*name, u8"Pok\u00e9dex");
}

TEST(JsonUtilsGetString, AcceptsEmptyString)
{
    // Arrange: a member whose value is the empty string.
    const auto doc = parse_doc(R"({ "name": "" })");

    // Act: look it up as a string.
    auto name = get_string(doc, "name");

    // Assert: empty is a valid string, distinct from missing.
    ASSERT_TRUE(name.has_value());
    EXPECT_TRUE(name->empty());
}

TEST(JsonUtilsGetString, RejectsNonStringMember)
{
    // Arrange: "name" exists but is an int.
    const auto doc = parse_doc(R"({ "name": 25 })");

    // Act: look it up as a string.
    auto name = get_string(doc, "name");

    // Assert: the wrong type yields nullopt.
    EXPECT_FALSE(name.has_value());
}

TEST(JsonUtilsGetString, MissingKeyReturnsNullopt)
{
    // Arrange: an object without "name".
    const auto doc = parse_doc("{}");

    // Act: look it up as a string.
    auto name = get_string(doc, "name");

    // Assert: the lookup reports absence.
    EXPECT_FALSE(name.has_value());
}

// --- pointer (chaining) overloads -------------------------------------------------

TEST(JsonUtilsPointerOverloads, NullPointerYieldsNullopt)
{
    // Arrange: a failed nested lookup, e.g. get_object returning nullptr.
    const auto doc = parse_doc(R"({ "type": "grass" })");
    const auto* nested = get_object(doc, "type");  // wrong type -> nullptr
    ASSERT_EQ(nested, nullptr);

    // Act: chain lookups through the null pointer.
    auto name = get_string(nested, "name");
    auto id = get_int(nested, "id");

    // Assert: the chaining overloads tolerate nullptr instead of
    // dereferencing it.
    EXPECT_FALSE(name.has_value());
    EXPECT_FALSE(id.has_value());
}

TEST(JsonUtilsPointerOverloads, ChainIntoNestedObject)
{
    // Arrange: the documented chaining pattern, get_string(get_object(...)).
    const auto doc = parse_doc(R"({ "type": { "name": "poison" } })");

    // Act: chain the lookups.
    auto name = get_string(get_object(doc, "type"), "name");

    // Assert: the nested value comes through.
    ASSERT_TRUE(name.has_value());
    EXPECT_EQ(*name, "poison");
}

TEST(JsonUtilsPointerOverloads, ChainStopsAtMissingNestedKey)
{
    // Arrange: the nested object exists but lacks the requested key.
    const auto doc = parse_doc(R"({ "type": { "url": "..." } })");

    // Act: chain the lookup of the missing inner key.
    auto name = get_string(get_object(doc, "type"), "name");

    // Assert: the outer object is found, only the inner lookup fails.
    EXPECT_NE(get_object(doc, "type"), nullptr);
    EXPECT_FALSE(name.has_value());
}
