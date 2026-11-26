#include "ui/main_frame.hpp"

#include <wx/mstream.h>
#include <wx/sizer.h>
#include <wx/statline.h>

#include <algorithm>
#include <cctype>
#include <memory>
#include <sstream>
#include <thread>

#include "parse/pokemon_parser.hpp"

namespace pokedex::ui
{

namespace
{

wxDECLARE_EVENT(EVT_POKE_RESULT, wxCommandEvent);
wxDEFINE_EVENT(EVT_POKE_RESULT, wxCommandEvent);

wxDECLARE_EVENT(EVT_SPRITE_READY, wxCommandEvent);
wxDEFINE_EVENT(EVT_SPRITE_READY, wxCommandEvent);

enum ResultKind
{
    kOk = 1,
    kNotFound = 2
};

}  // namespace

MainFrame::MainFrame()
    : wxFrame(nullptr, wxID_ANY, L"Desktop Pok\u00E9dex", wxDefaultPosition, wxSize(560, 640))
{
    auto* panel = new wxPanel(this);
    auto* vbox = new wxBoxSizer(wxVERTICAL);

    // --- Search row ---------------------------------------------------------
    auto* hbox = new wxBoxSizer(wxHORIZONTAL);
    search_box_ = new wxTextCtrl(panel, wxID_ANY, "1", wxDefaultPosition,
                                 wxDefaultSize, wxTE_PROCESS_ENTER);
    prev_btn_ = new wxButton(panel, wxID_BACKWARD, L"\u25C0");  // ◀
    next_btn_ = new wxButton(panel, wxID_FORWARD, L"\u25B6");   // ▶
    hbox->Add(prev_btn_, 0, wxRIGHT, 4);
    hbox->Add(search_box_, 1, wxRIGHT, 4);
    hbox->Add(next_btn_, 0);
    vbox->Add(hbox, 0, wxEXPAND | wxALL, 10);

    // --- Title --------------------------------------------------------------
    title_ = new wxStaticText(panel, wxID_ANY, L"Loading\u2026",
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
    Bind(EVT_POKE_RESULT, &MainFrame::on_result, this);
    Bind(EVT_SPRITE_READY, &MainFrame::on_sprite, this);

    load_by_query("1");
}

MainFrame::~MainFrame()
{
    shutting_down_ = true;
}

void MainFrame::on_search(wxCommandEvent&)
{
    load_by_query(search_box_->GetValue());
}

void MainFrame::load_by_query(const wxString& query)
{
    const std::string q = query.Strip(wxString::both).Lower().ToStdString();
    if (q.empty())
    {
        return;
    }

    search_box_->Disable();
    title_->SetLabel(L"Loading\u2026");
    details_->SetLabel("");
    sprite_->SetBitmap(wxNullBitmap);

    // Fetch off-thread; the reply is marshalled back via wxQueueEvent.
    std::thread worker([this, q]
    {
        auto body = client_.get("/pokemon/" + q);
        if (shutting_down_)
        {
            return;
        }
        auto* evt = new wxCommandEvent(EVT_POKE_RESULT, GetId());
        evt->SetInt(body ? kOk : kNotFound);
        if (body)
        {
            evt->SetString(wxString::FromUTF8(body->c_str()));
        }
        wxQueueEvent(this, evt);
    });
    worker.detach();
}

void MainFrame::on_result(wxCommandEvent& event)
{
    if (event.GetInt() != kOk)
    {
        show_error(L"Pok\u00E9mon not found: " + search_box_->GetValue());
        return;
    }

    const std::string json = event.GetString().ToUTF8().data();
    auto pokemon = parse::parse_pokemon(json);
    if (!pokemon || pokemon->id <= 0)
    {
        show_error(L"Failed to parse Pok\u00E9API response.");
        return;
    }

    render(*pokemon);

    // Fetch the sprite image on a second worker thread.
    if (!pokemon->sprite_url.empty())
    {
        const std::string url = pokemon->sprite_url;
        std::thread sprite_worker([this, url]
        {
            auto bytes = client_.get_url(url);
            if (shutting_down_ || !bytes)
            {
                return;
            }
            auto* evt = new wxCommandEvent(EVT_SPRITE_READY, GetId());
            evt->SetClientData(new std::string(std::move(*bytes)));
            wxQueueEvent(this, evt);
        });
        sprite_worker.detach();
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

void MainFrame::render(const model::Pokemon& p)
{
    search_box_->Enable();
    current_id_ = p.id;

    std::ostringstream name;
    name << "#" << p.id << "  ";
    if (!p.name.empty())
    {
        name << static_cast<char>(std::toupper(static_cast<unsigned char>(p.name.front())))
             << p.name.substr(1);
    }
    title_->SetLabel(wxString::FromUTF8(name.str()));

    std::ostringstream det;
    det << "Types: ";
    for (std::size_t i = 0; i < p.types.size(); ++i)
    {
        det << (i ? " / " : "") << p.types[i];
    }
    det << "\nHeight: " << (p.height / 10.0) << " m"
        << "\nWeight: " << (p.weight / 10.0) << " kg";
    if (!p.abilities.empty())
    {
        det << "\nAbilities: ";
        for (std::size_t i = 0; i < p.abilities.size(); ++i)
        {
            det << (i ? ", " : "") << p.abilities[i];
        }
    }
    det << "\n\nBase stats:";
    for (const auto& s : p.stats)
    {
        det << "\n  " << s.name << ": " << s.value;
    }

    details_->SetLabel(wxString::FromUTF8(det.str()));
}

void MainFrame::show_error(const wxString& message)
{
    search_box_->Enable();
    title_->SetLabel("Not found");
    details_->SetLabel("");
    wxLogWarning(message);
}

}  // namespace pokedex::ui
