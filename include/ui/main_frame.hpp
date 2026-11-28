#pragma once

#include <wx/wx.h>

#include <string>
#include <vector>

#include "model/pokemon.hpp"
#include "service/pokedex_service.hpp"

namespace pokedex::ui
{

/// Main application window: search box, sprite, and detail panel.
/// HTTP is delegated to service::PokedexService, which marshalls replies
/// back to the UI thread via wxQueueEvent.
class MainFrame : public wxFrame
{
public:
    MainFrame();
    ~MainFrame() override;

    void load_by_query(const wxString& query);

    /// Name of the version group currently selected in the dropdown
    /// (empty until the version-group list has been loaded).
    wxString selected_version_group() const;

private:
    void on_search(wxCommandEvent& event);
    void on_result(wxCommandEvent& event);
    void on_sprite(wxCommandEvent& event);
    void on_version_groups(wxCommandEvent& event);

    void render(const model::Pokemon& pokemon);
    void show_error(const wxString& message);

    /// Presentation-string builders used by render().
    static std::string format_title(const model::Pokemon& pokemon);
    static std::string format_details(const model::Pokemon& pokemon);

    /// Declared first so it is destroyed last, keeping its shutdown flag
    /// live while the rest of the frame tears down.
    service::PokedexService service_;

    int current_id_ = 1;

    /// Version-group names fetched from /version-group?limit=1000 at startup.
    std::vector<std::string> version_group_names_;

    wxTextCtrl* search_box_ = nullptr;
    wxChoice* version_choice_ = nullptr;  // lists version groups
    wxStaticText* title_ = nullptr;
    wxStaticText* details_ = nullptr;
    wxStaticBitmap* sprite_ = nullptr;
    wxButton* prev_btn_ = nullptr;
    wxButton* next_btn_ = nullptr;
};

}  // namespace pokedex::ui
