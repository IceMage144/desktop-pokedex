#include "service/pokedex_service.hpp"

#include <thread>

namespace pokedex::service
{

wxDEFINE_EVENT(EVT_POKE_RESULT, wxCommandEvent);
wxDEFINE_EVENT(EVT_SPRITE_READY, wxCommandEvent);
wxDEFINE_EVENT(EVT_VERSIONS_READY, wxCommandEvent);
wxDEFINE_EVENT(EVT_VERSION_GROUPS_READY, wxCommandEvent);

PokedexService::PokedexService(wxEvtHandler* reply_to)
    : reply_to_(reply_to)
{
}

PokedexService::~PokedexService()
{
    // Stops in-flight workers from queueing replies into a dying UI tree.
    shutting_down_ = true;
}

void PokedexService::fetch_versions()
{
    std::thread worker([this]
    {
        auto body = client_.get("/version?limit=1000");
        if (shutting_down_)
        {
            return;
        }
        auto* event = new wxCommandEvent(EVT_VERSIONS_READY, wxID_ANY);
        if (body)
        {
            event->SetString(wxString::FromUTF8(body->c_str()));
        }
        wxQueueEvent(reply_to_, event);
    });
    worker.detach();
}

void PokedexService::fetch_version_groups()
{
    std::thread worker([this]
    {
        auto body = client_.get("/version-group?limit=1000");
        if (shutting_down_)
        {
            return;
        }
        auto* event = new wxCommandEvent(EVT_VERSION_GROUPS_READY, wxID_ANY);
        if (body)
        {
            event->SetString(wxString::FromUTF8(body->c_str()));
        }
        wxQueueEvent(reply_to_, event);
    });
    worker.detach();
}

void PokedexService::fetch_pokemon(const std::string& query)
{
    std::thread worker([this, query]
    {
        auto body = client_.get("/pokemon/" + query);
        if (shutting_down_)
        {
            return;
        }
        auto* event = new wxCommandEvent(EVT_POKE_RESULT, wxID_ANY);
        event->SetInt(body ? kOk : kNotFound);
        if (body)
        {
            event->SetString(wxString::FromUTF8(body->c_str()));
        }
        wxQueueEvent(reply_to_, event);
    });
    worker.detach();
}

void PokedexService::fetch_sprite(const std::string& url)
{
    std::thread worker([this, url]
    {
        auto bytes = client_.get_url(url);
        if (shutting_down_ || !bytes)
        {
            return;
        }
        auto* event = new wxCommandEvent(EVT_SPRITE_READY, wxID_ANY);
        event->SetClientData(new std::string(std::move(*bytes)));
        wxQueueEvent(reply_to_, event);
    });
    worker.detach();
}

}  // namespace pokedex::service
