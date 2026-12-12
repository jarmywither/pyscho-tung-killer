#include "grip.h"
#include "../gui/popup_layer.h"
#include "imgui.h"

void gui_grip(const char* id, float x, float y, float w, float h, bool* dragging)
{
    ImGui::SetCursorScreenPos(ImVec2(x, y));
    ImGui::InvisibleButton(id, ImVec2(w, h));

    if (ImGui::IsItemActive() && !gui_popup_layer(id, 0.f, 0.f, -1.f, 0.f)) {
        *dragging = true;
    } else {
        *dragging = false;
    }

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImU32 dark = IM_COL32(0, 0, 0, 255);
    ImU32 light = IM_COL32(135, 144, 127, 255);

    const int lengths[3] = {11, 7, 3};
    for (int i = 0; i < 3; ++i) {
        const int length = lengths[i];
        const int offset = i * 4;
        for (int xx = -length; xx <= 0; ++xx)
            dl->AddRectFilled(ImVec2(x + xx, y + offset - xx),
                              ImVec2(x + xx + 1.f, y + offset - xx + 1.f), dark);
        for (int xx = 1 - length; xx <= 0; ++xx)
            dl->AddRectFilled(ImVec2(x + xx, y + offset + 1 - xx),
                              ImVec2(x + xx + 1.f, y + offset + 2 - xx), light);
    }
}
