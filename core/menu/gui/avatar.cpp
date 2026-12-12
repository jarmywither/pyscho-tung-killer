#include "avatar.h"
#include "imgui.h"

bool gui_avatar_draw(int /*texture_id*/, float x, float y, float size)
{
    ImDrawList* dl = ImGui::GetWindowDrawList();
    // Placeholder: draw a rounded square until real texture loading is wired up
    dl->AddRectFilled(ImVec2(x, y), ImVec2(x + size, y + size), IM_COL32(58, 66, 51, 255));
    dl->AddRect(ImVec2(x, y), ImVec2(x + size, y + size), IM_COL32(128, 128, 128, 255));
    return true;
}
