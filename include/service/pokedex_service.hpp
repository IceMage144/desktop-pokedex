#pragma once

#include <wx/event.h>

#include <atomic>
#include <string>

#include "api/pokeapi_client.hpp"

namespace pokedex::service
{

/// Payload of EVT_POKE_RESULT (wxCommandEvent::GetInt).
enum PokeResultKind
{
    kOk = 1,
    kNotFound = 2
};

// Reply events queued to the handler passed at construction.
wxDECLARE_EVENT(EVT_POKE_RESULT, wxCommandEvent);
wxDECLARE_EVENT(EVT_SPRITE_READY, wxCommandEvent);
wxDECLARE_EVENT(EVT_VERSIONS_READY, wxCommandEvent);
wxDECLARE_EVENT(EVT_VERSION_GROUPS_READY, wxCommandEvent);

/// PokéAPI access: every request runs on a detached worker thread and the
/// reply is marshalled back to the UI thread via wxQueueEvent on reply_to_.
///
///  - fetch_versions() -> EVT_VERSIONS_READY, string = JSON body (empty on failure)
///  - fetch_version_groups() -> EVT_VERSION_GROUPS_READY, string = JSON body
///                        (empty on failure)
///  - fetch_pokemon()  -> EVT_POKE_RESULT, int = PokeResultKind,
///                        string = JSON body when kOk
///  - fetch_sprite()   -> EVT_SPRITE_READY, client data = new std::string with
///                        the PNG bytes (ownership transfers to the handler)
class PokedexService
{
public:
    /// reply_to_ must outlive the service (typically the owning frame).
    explicit PokedexService(wxEvtHandler* reply_to);
    ~PokedexService();

    PokedexService(const PokedexService&) = delete;
    PokedexService& operator=(const PokedexService&) = delete;

    void fetch_versions();
    void fetch_version_groups();
    void fetch_pokemon(const std::string& query);
    void fetch_sprite(const std::string& url);

private:
    wxEvtHandler* reply_to_;
    api::PokeApiClient client_;
    std::atomic<bool> shutting_down_{false};
};

}  // namespace pokedex::service
