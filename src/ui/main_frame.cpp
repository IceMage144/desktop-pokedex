#include "ui/main_frame.hpp"

#include <wx/mstream.h>
#include <wx/notebook.h>
#include <wx/sizer.h>
#include <wx/statline.h>

#include <algorithm>
#include <cctype>
#include <memory>
#include <sstream>

#include "parse/pokemon_parser.hpp"
#include "parse/version_parser.hpp"

namespace pokedex::ui
{

MainFrame::MainFrame()
    : wxFrame(nullptr, wxID_ANY, L"Desktop Pokédex", wxDefaultPosition, wxSize(560, 640)),
      service_(this)
{
    auto* panel = new wxPanel(this);
    auto* vbox = new wxBoxSizer(wxVERTICAL);

    // --- Search row ---------------------------------------------------------
    auto* hbox = new wxBoxSizer(wxHORIZONTAL);
    search_box_ = new wxTextCtrl(panel, wxID_ANY, "1", wxDefaultPosition,
                                 wxDefaultSize, wxTE_PROCESS_ENTER);
    prev_btn_ = new wxButton(panel, wxID_BACKWARD, L"\u25C0");  // ◀
    next_btn_ = new wxButton(panel, wxID_FORWARD, L"\u25B6");   // ▶
    version_choice_ = new wxChoice(panel, wxID_ANY);
    version_choice_->SetToolTip("PokéAPI version group");
    hbox->Add(prev_btn_, 0, wxRIGHT, 4);
    hbox->Add(search_box_, 1, wxRIGHT, 4);
    hbox->Add(version_choice_, 0, wxRIGHT, 4);
    hbox->Add(next_btn_, 0);
    vbox->Add(hbox, 0, wxEXPAND | wxALL, 10);

    // --- Title --------------------------------------------------------------
    title_ = new wxStaticText(panel, wxID_ANY, "Loading...",
                              wxDefaultPosition, wxDefaultSize, wxALIGN_CENTER_HORIZONTAL);
    title_->SetFont(title_->GetFont().Bold().Scaled(1.4f));
    vbox->Add(title_, 0, wxALIGN_CENTER | wxBOTTOM, 8);

    // --- Sprite -------------------------------------------------------------
    sprite_ = new wxStaticBitmap(panel, wxID_ANY, wxNullBitmap);
    vbox->Add(sprite_, 0, wxALIGN_CENTER | wxBOTTOM, 10);

    vbox->Add(new wxStaticLine(panel), 0, wxEXPAND | wxBOTTOM, 4);

    // --- Tabs: Overview / Moves ---------------------------------------------
    // The title and sprite live above the notebook, so switching tabs never
    // touches them; only the details text and the moves table swap.
    notebook_ = new wxNotebook(panel, wxID_ANY);

    auto* overview_page = new wxPanel(notebook_);
    details_ = new wxStaticText(overview_page, wxID_ANY, "");
    {
        auto* page_box = new wxBoxSizer(wxVERTICAL);
        page_box->Add(details_, 1, wxEXPAND | wxALL, 12);
        overview_page->SetSizer(page_box);
    }

    auto* moves_page = new wxPanel(notebook_);
    moves_label_ = new wxStaticText(moves_page, wxID_ANY, "Level-up moves:");
    moves_label_->SetFont(moves_label_->GetFont().Bold());
    moves_table_ = new wxListCtrl(moves_page, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                  wxLC_REPORT | wxLC_SINGLE_SEL);
    // A non-zero minimum keeps the first layout pass from populating a
    // degenerate (empty) client area, which is where the stale pixels come from.
    moves_table_->SetMinSize(wxSize(240, 160));
    moves_table_->InsertColumn(0, "Level", wxLIST_FORMAT_LEFT, 70);
    moves_table_->InsertColumn(1, "Move", wxLIST_FORMAT_LEFT, 220);
    {
        auto* page_box = new wxBoxSizer(wxVERTICAL);
        page_box->Add(moves_label_, 0, wxLEFT | wxRIGHT | wxTOP, 12);
        page_box->Add(moves_table_, 1, wxEXPAND | wxALL, 12);
        moves_page->SetSizer(page_box);
    }

    notebook_->AddPage(overview_page, "Overview");
    notebook_->AddPage(moves_page, "Moves");
    vbox->Add(notebook_, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 10);

    panel->SetSizerAndFit(vbox);

    search_box_->Bind(wxEVT_TEXT_ENTER, &MainFrame::on_search, this);
    notebook_->Bind(wxEVT_NOTEBOOK_PAGE_CHANGED, [this](wxBookCtrlEvent& event)
        {
            // The Moves page is hidden while Overview is shown; the native
            // list control may keep stale pixels until forced to repaint.
            if (event.GetSelection() == 1)
            {
                repaint_moves_table();
            }
        });
    version_choice_->Bind(wxEVT_CHOICE, [this](wxCommandEvent&)
        {
            refresh_moves_table();
        });
    prev_btn_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&)
        {
            if (current_id_ > 1)
            {
                load_by_query(wxString::Format("%d", current_id_ - 1));
            }
        });
    next_btn_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&)
        {
            load_by_query(wxString::Format("%d", current_id_ + 1));
        });
    Bind(service::EVT_POKE_RESULT, &MainFrame::on_result, this);
    Bind(service::EVT_SPRITE_READY, &MainFrame::on_sprite, this);
    Bind(service::EVT_VERSION_GROUPS_READY, &MainFrame::on_version_groups, this);

    service_.fetch_version_groups();
    load_by_query("1");
}

MainFrame::~MainFrame() = default;

wxString MainFrame::selected_version_group() const
{
    if (!version_choice_ || version_choice_->GetSelection() == wxNOT_FOUND)
    {
        return {};
    }
    return version_choice_->GetStringSelection();
}

void MainFrame::on_version_groups(wxCommandEvent& event)
{
    if (event.GetString().empty())
    {
        wxLogWarning("Failed to fetch PokéAPI version groups.");
        return;
    }

    // Keep std::string explicit (see on_result for why).
    const std::string json = event.GetString().ToUTF8().data();
    version_group_names_ = parse::parse_version_group_names(json);
    if (version_group_names_.empty())
    {
        wxLogWarning("Failed to parse PokéAPI version-group response.");
        return;
    }

    wxArrayString items;
    items.reserve(version_group_names_.size());
    for (const auto& name : version_group_names_)
    {
        items.push_back(wxString::FromUTF8(name));
    }
    version_choice_->Set(items);
    version_choice_->SetSelection(0);
    version_choice_->GetParent()->Layout();
    // SetSelection does not emit wxEVT_CHOICE, so populate the table directly:
    // a Pokémon may already be displayed from before the list loaded.
    refresh_moves_table();
}

void MainFrame::on_search(wxCommandEvent&)
{
    load_by_query(search_box_->GetValue());
}

void MainFrame::load_by_query(const wxString& query)
{
    const auto trimmed_query = query.Strip(wxString::both).Lower().ToStdString();
    if (trimmed_query.empty())
    {
        return;
    }

    search_box_->Disable();
    title_->SetLabel("Loading...");
    details_->SetLabel("");
    sprite_->SetBitmap(wxNullBitmap);
    displayed_moves_.clear();
    moves_table_->DeleteAllItems();

    service_.fetch_pokemon(trimmed_query);
}

void MainFrame::on_result(wxCommandEvent& event)
{
    if (event.GetInt() != service::kOk)
    {
        show_error(L"Pokémon not found: " + search_box_->GetValue());
        return;
    }

    // Keep std::string explicit: with auto this would deduce a dangling
    // const char* into the temporary buffer owned by ToUTF8()'s result.
    const std::string json = event.GetString().ToUTF8().data();
    auto pokemon = parse::parse_pokemon(json);
    if (!pokemon || pokemon->id <= 0)
    {
        show_error(L"Failed to parse PokéAPI response.");
        return;
    }

    render(*pokemon);

    if (!pokemon->sprite_url.empty())
    {
        service_.fetch_sprite(pokemon->sprite_url);
    }
}

void MainFrame::on_sprite(wxCommandEvent& event)
{
    std::unique_ptr<std::string> data(
        static_cast<std::string*>(event.GetClientData()));
    if (!data)
    {
        return;
    }

    wxMemoryInputStream stream(data->data(), data->size());
    wxImage img(stream, wxBITMAP_TYPE_PNG);
    if (img.IsOk())
    {
        sprite_->SetBitmap(wxBitmap(img));
        // The bitmap arrives after initial layout; refit so the widgets
        // below the sprite are pushed down instead of overlapping it.
        sprite_->GetParent()->Layout();
        Layout();
        // That refit moves and resizes the move table, so force a clean
        // repaint: otherwise its old, un-erased pixels stay on screen.
        repaint_moves_table();
    }
}

std::string MainFrame::format_title(const model::Pokemon& pokemon)
{
    std::ostringstream title;
    title << "#" << pokemon.id << "  ";
    if (!pokemon.name.empty())
    {
        title << static_cast<char>(std::toupper(static_cast<unsigned char>(pokemon.name.front())))
              << pokemon.name.substr(1);
    }
    return title.str();
}

std::string MainFrame::format_details(const model::Pokemon& pokemon)
{
    std::ostringstream details;
    details << "Types: ";
    for (std::size_t i = 0; i < pokemon.types.size(); ++i)
    {
        details << (i ? " / " : "") << pokemon.types[i];
    }
    details << "\nHeight: " << (pokemon.height / 10.0) << " m"
            << "\nWeight: " << (pokemon.weight / 10.0) << " kg";
    if (!pokemon.abilities.empty())
    {
        details << "\nAbilities: ";
        for (std::size_t i = 0; i < pokemon.abilities.size(); ++i)
        {
            details << (i ? ", " : "") << pokemon.abilities[i];
        }
    }
    details << "\n\nBase stats:";
    for (const auto& stat : pokemon.stats)
    {
        details << "\n  " << stat.name << ": " << stat.value;
    }
    return details.str();
}

void MainFrame::render(const model::Pokemon& pokemon)
{
    search_box_->Enable();
    current_id_ = pokemon.id;
    title_->SetLabel(wxString::FromUTF8(format_title(pokemon)));
    details_->SetLabel(wxString::FromUTF8(format_details(pokemon)));
    // Relayout before filling the table: the details label changed height, so
    // the table must get its final geometry while it is still empty, otherwise
    // the first rows are drawn against the previous, now stale, background.
    details_->GetParent()->Layout();
    Layout();

    displayed_moves_ = pokemon.moves;
    refresh_moves_table();
}

void MainFrame::refresh_moves_table()
{
    // Freeze the native control while the rows are swapped: inserting and
    // deleting items one by one lets SysListView32 repaint only the regions it
    // knows about, which leaves stale pixels ("gibberish") over cells that are
    // only corrected once a hover forces a full repaint.
    moves_table_->Freeze();
    moves_table_->DeleteAllItems();

    // Keep only the level-up moves of the selected version group.
    const std::string version_group = selected_version_group().ToUTF8().data();
    std::vector<const model::Move*> level_up_moves;
    for (const auto& move : displayed_moves_)
    {
        if (move.learn_method == "level-up" && move.version_group == version_group)
        {
            level_up_moves.push_back(&move);
        }
    }

    std::stable_sort(level_up_moves.begin(), level_up_moves.end(),
        [](const model::Move* a, const model::Move* b)
        {
            return a->level < b->level;
        });

    for (const auto* move : level_up_moves)
    {
        const long row = moves_table_->InsertItem(moves_table_->GetItemCount(),
                                                  wxString::Format("%d", move->level));
        moves_table_->SetItem(row, 1, wxString::FromUTF8(move->name));
    }

    // Size the move column to its content; with no rows fall back to the
    // header width so wxLIST_AUTOSIZE does not collapse the column to zero.
    moves_table_->SetColumnWidth(1, level_up_moves.empty()
                                        ? wxLIST_AUTOSIZE_USEHEADER
                                        : wxLIST_AUTOSIZE);
    moves_table_->Thaw();
    repaint_moves_table();
}

void MainFrame::repaint_moves_table()
{
    // Full, synchronous repaint: the table is resized by the surrounding
    // layout passes (notably when the sprite arrives after the initial fit),
    // and the native list control does not always erase its old background.
    moves_table_->Refresh();
    moves_table_->Update();
}

void MainFrame::show_error(const wxString& message)
{
    search_box_->Enable();
    title_->SetLabel("Not found");
    details_->SetLabel("");
    displayed_moves_.clear();
    moves_table_->DeleteAllItems();
    wxLogWarning(message);
}

}  // namespace pokedex::ui
