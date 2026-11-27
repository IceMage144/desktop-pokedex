#pragma once

#include <optional>
#include <string>

#include <rapidjson/document.h>

namespace pokedex::parse
{

// Reusable RapidJSON lookup helpers for the parsers.
// Each performs a single FindMember pass, unlike the HasMember + operator[]
// pattern which searches the object twice.

/// Find a member by key in a JSON object, without checking its type.
/// For typed lookups prefer get_int/get_string/get_array/get_object below.
inline const rapidjson::Value* find(const rapidjson::Value& obj, const char* key)
{
    if (!obj.IsObject())
    {
        return nullptr;
    }
    auto it = obj.FindMember(key);
    return it != obj.MemberEnd() ? &it->value : nullptr;
}

/// Find an array member. Returns nullptr if obj is not an object,
/// the key is missing, or the member is not an array.
inline const rapidjson::Value* get_array(const rapidjson::Value& obj, const char* key)
{
    if (const auto* v = find(obj, key); v && v->IsArray())
    {
        return v;
    }
    return nullptr;
}

/// Find an object member. Returns nullptr if obj is not an object,
/// the key is missing, or the member is not an object.
inline const rapidjson::Value* get_object(const rapidjson::Value& obj, const char* key)
{
    if (const auto* v = find(obj, key); v && v->IsObject())
    {
        return v;
    }
    return nullptr;
}

/// Find an integer member. Returns std::nullopt if missing or not an int.
inline std::optional<int> get_int(const rapidjson::Value& obj, const char* key)
{
    if (const auto* v = find(obj, key); v && v->IsInt())
    {
        return v->GetInt();
    }
    return std::nullopt;
}

/// Find a string member. Returns std::nullopt if missing or not a string.
inline std::optional<std::string> get_string(const rapidjson::Value& obj, const char* key)
{
    if (const auto* v = find(obj, key); v && v->IsString())
    {
        return std::string(v->GetString(), v->GetStringLength());
    }
    return std::nullopt;
}

/// Chaining overloads for the scalar getters: they accept the pointer
/// returned by find()/get_object()/get_array() and tolerate nullptr, so a
/// nested lookup fits in a single conditional:
///   if (auto name = get_string(get_object(type_entry, "type"), "name")) { ... }
inline std::optional<int> get_int(const rapidjson::Value* obj, const char* key)
{
    return obj ? get_int(*obj, key) : std::nullopt;
}

inline std::optional<std::string> get_string(const rapidjson::Value* obj, const char* key)
{
    return obj ? get_string(*obj, key) : std::nullopt;
}

}  // namespace pokedex::parse
