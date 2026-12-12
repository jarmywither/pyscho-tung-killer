#include "color.h"
#include "../gui/popup_layer.h"
#include "imgui.h"

void gui_color_picker(const char* id, float x, float y, int* argb)
{
    const float sz = 14.f;
    ImVec2 r0(x, y);
    ImVec2 r1(x + sz, y + sz);

    ImGui::SetCursorScreenPos(r0);
    ImGui::InvisibleButton(id, ImVec2(sz, sz));

    if (ImGui::IsItemClicked() && !gui_popup_layer(id, 0.f, 0.f, -1.f, 0.f)) {
        // Toggle open/close state: since we track via popup id, we rely on caller
        // passing popup layer state. Here we just render the swatch.
    }

    unsigned char r = (unsigned char)((*argb >> 16) & 0xFF);
    unsigned char g = (unsigned char)((*argb >> 8) & 0xFF);
    unsigned char b = (unsigned char)(*argb & 0xFF);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(ImVec2(r0.x + 1.f, r0.y + 1.f), ImVec2(r1.x - 1.f, r1.y - 1.f), IM_COL32(r, g, b, 255));
    dl->AddRectFilled(r0, ImVec2(r1.x, r0.y + 1.f), IM_COL32(0, 0, 0, 255));
    dl->AddRectFilled(r0, ImVec2(r0.x + 1.f, r1.y), IM_COL32(0, 0, 0, 255));
    dl->AddRectFilled(ImVec2(r0.x, r1.y - 1.f), r1, IM_COL32(128, 128, 128, 255));
    dl->AddRectFilled(ImVec2(r1.x - 1.f, r0.y), r1, IM_COL32(128, 128, 128, 255));
}
