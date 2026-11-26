#include <wx/app.h>

#include "ui/main_frame.hpp"

namespace pokedex::app {

class PokedexApp : public wxApp {
public:
    bool OnInit() override {
        wxSetAppName("desktop-pokedex");
        auto* frame = new ui::MainFrame();
        frame->Show(true);
        SetTopWindow(frame);
        return true;
    }
};

}  // namespace pokedex::app

wxIMPLEMENT_APP(pokedex::app::PokedexApp);
