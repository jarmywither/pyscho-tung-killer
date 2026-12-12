#include "font.h"
#include "imgui.h"

/* Font registration placeholder. The real TTF loading happens via the
   application's font system; this module keeps the two slot indices used by
   the gui widgets (regular and bold). */
void gui_fonts_init(void)
{
    /* Nothing to do here; fonts are loaded by the menu host. */
}

void* gui_font_get(int /*index*/)
{
    return ImGui::GetFont();
}
