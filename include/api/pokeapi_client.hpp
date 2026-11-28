#pragma once

#include <functional>
#include <optional>
#include <string>

namespace pokedex::api
{

/// Thin libcurl wrapper. Synchronous fetch; run from a worker thread to keep
/// the wxWidgets UI loop free (see service::PokedexService for the async
/// plumbing).
class PokeApiClient
{
public:
    explicit PokeApiClient(std::string base_url = "https://pokeapi.co/api/v2");

    /// GET <base>/<path>; returns response body, or nullopt on failure.
    std::optional<std::string> get(const std::string& path) const;

    /// GET an absolute URL (e.g. a sprite CDN link).
    std::optional<std::string> get_url(const std::string& url) const;

    void set_timeout_ms(long ms)
    {
        timeout_ms_ = ms;
    }

private:
    std::optional<std::string> perform(const std::string& url) const;

    std::string base_url_;
    long timeout_ms_ = 10000;
};

}  // namespace pokedex::api
