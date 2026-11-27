#pragma once

#include <wx/wx.h>

#include <atomic>
#include <string>

#include "api/pokeapi_client.hpp"
#include "model/pokemon.hpp"

namespace pokedex::ui
{

/// Main application window: search box, sprite, and detail panel.
/// HTTP runs on detached worker threads; results are marshalled back to
/// the UI thread via wxQueueEvent.
class MainFrame : public wxFrame
{
public:
    MainFrame();
    ~MainFrame() override;

    void load_by_query(const wxString& query);

private:
    void on_search(wxCommandEvent& event);
    void on_result(wxCommandEvent& event);
    void on_sprite(wxCommandEvent& event);

    void render(const model::Pokemon& pokemon);
    void show_error(const wxString& message);

    api::PokeApiClient client_;
    int current_id_ = 1;
    std::atomic<bool> shutting_down_{false};

    wxTextCtrl* search_box_ = nullptr;
    wxStaticText* title_ = nullptr;
    wxStaticText* details_ = nullptr;
    wxStaticBitmap* sprite_ = nullptr;
    wxButton* prev_btn_ = nullptr;
    wxButton* next_btn_ = nullptr;
};

}  // namespace pokedex::ui
