#include <wx/app.h>
#include <wx/image.h>
#include <wx/utils.h>

#include "ui/main_frame.hpp"

namespace pokedex::app
{

class PokedexApp : public wxApp
{
public:
    bool OnInit() override
    {
        SetAppName("desktop-pokedex");
        wxInitAllImageHandlers();
        auto* frame = new ui::MainFrame();
        frame->Show(true);
        SetTopWindow(frame);
        return true;
    }
};

}  // namespace pokedex::app

wxIMPLEMENT_APP(pokedex::app::PokedexApp);
