#include "api/pokeapi_client.hpp"

#include <curl/curl.h>

#include <stdexcept>

namespace pokedex::api
{

namespace
{

std::size_t write_cb(char* data, std::size_t size, std::size_t count, void* user)
{
    auto* out = static_cast<std::string*>(user);
    out->append(data, size * count);
    return size * count;
}

struct CurlGlobal
{
    CurlGlobal()
    {
        curl_global_init(CURL_GLOBAL_DEFAULT);
    }

    ~CurlGlobal()
    {
        curl_global_cleanup();
    }
};

}  // namespace

PokeApiClient::PokeApiClient(std::string base_url) : base_url_(std::move(base_url))
{
    static CurlGlobal init_once;
}

std::optional<std::string> PokeApiClient::get(const std::string& path) const
{
    return perform(base_url_ + path);
}

std::optional<std::string> PokeApiClient::get_url(const std::string& url) const
{
    return perform(url);
}

std::optional<std::string> PokeApiClient::perform(const std::string& url) const
{
    CURL* curl_easy_handle = curl_easy_init();
    if (!curl_easy_handle)
    {
        return std::nullopt;
    }

    std::string body;

    curl_easy_setopt(curl_easy_handle, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl_easy_handle, CURLOPT_WRITEFUNCTION, write_cb);
    curl_easy_setopt(curl_easy_handle, CURLOPT_WRITEDATA, &body);
    curl_easy_setopt(curl_easy_handle, CURLOPT_TIMEOUT_MS, timeout_ms_);
    curl_easy_setopt(curl_easy_handle, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl_easy_handle, CURLOPT_USERAGENT, "desktop-pokedex/0.1");

    const CURLcode res = curl_easy_perform(curl_easy_handle);
    long http_code = 0;
    curl_easy_getinfo(curl_easy_handle, CURLINFO_RESPONSE_CODE, &http_code);
    curl_easy_cleanup(curl_easy_handle);

    if (res != CURLE_OK || http_code != 200)
    {
        return std::nullopt;
    }
    return body;
}

}  // namespace pokedex::api
