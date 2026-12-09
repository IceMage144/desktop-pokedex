#pragma once

#include <wx/notebook.h>
#include <wx/wx.h>
#include <wx/listctrl.h>

#include <string>
#include <vector>

#include "model/pokemon.hpp"
#include "service/pokedex_service.hpp"

namespace pokedex::ui
{

/// Main application window: search box, title and sprite above an
/// Overview/Moves notebook, so tab switches never touch the header.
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
    // --- Construction helpers (called from the constructor) ------------------
    /// Search row: previous/next buttons, search box and version dropdown.
    void create_search_row(wxBoxSizer* vbox);

    /// Pokémon title and sprite, plus the separator line below them.
    void create_header(wxBoxSizer* vbox);

    /// Overview notebook page: the details text. Requires notebook_ to exist.
    void create_overview_tab();

    /// Moves notebook page: the level-up moves table. Requires notebook_.
    void create_moves_tab();

    void on_search(wxCommandEvent& event);
    void on_result(wxCommandEvent& event);
    void on_sprite(wxCommandEvent& event);
    void on_version_groups(wxCommandEvent& event);

    void render(const model::Pokemon& pokemon);
    void show_error(const wxString& message);

    /// Rebuild the level-up move table from the moves of the displayed Pokémon,
    /// keeping only those learned via "level-up" in the selected version group,
    /// ordered by ascending level.
    void refresh_moves_table();

    /// Force a full, immediate repaint of the move table.
    void repaint_moves_table();

    /// Presentation-string builders used by render().
    static std::string format_title(const model::Pokemon& pokemon);
    static std::string format_details(const model::Pokemon& pokemon);

    /// Declared first so it is destroyed last, keeping its shutdown flag
    /// live while the rest of the frame tears down.
    service::PokedexService service_;

    int current_id_ = 1;

    /// Version-group names fetched from /version-group?limit=1000 at startup.
    std::vector<std::string> version_group_names_;

    /// Every move entry of the Pokémon currently displayed, across all version
    /// groups and learn methods; the table filters them on demand.
    std::vector<model::Move> displayed_moves_;

    wxTextCtrl* search_box_ = nullptr;
    wxPanel* panel_ = nullptr;            // single child of the frame
    wxChoice* version_choice_ = nullptr;  // lists version groups
    wxNotebook* notebook_ = nullptr;      // Overview / Moves pages
    wxStaticText* title_ = nullptr;
    wxStaticText* details_ = nullptr;
    wxStaticText* moves_label_ = nullptr;
    wxListCtrl* moves_table_ = nullptr;
    wxStaticBitmap* sprite_ = nullptr;
    wxButton* prev_btn_ = nullptr;
    wxButton* next_btn_ = nullptr;
};

}  // namespace pokedex::ui
