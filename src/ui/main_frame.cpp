#include "ui/main_frame.hpp"

#include <wx/mstream.h>
#include <wx/sizer.h>
#include <wx/statline.h>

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

    vbox->Add(new wxStaticLine(panel), 0, wxEXPAND | wxBOTTOM, 10);

    // --- Details ------------------------------------------------------------
    details_ = new wxStaticText(panel, wxID_ANY, "");
    vbox->Add(details_, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 12);

    panel->SetSizerAndFit(vbox);

    search_box_->Bind(wxEVT_TEXT_ENTER, &MainFrame::on_search, this);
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
}

void MainFrame::show_error(const wxString& message)
{
    search_box_->Enable();
    title_->SetLabel("Not found");
    details_->SetLabel("");
    wxLogWarning(message);
}

}  // namespace pokedex::ui
