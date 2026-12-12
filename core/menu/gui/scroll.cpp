#include "scroll.h"
#include "../gui/popup_layer.h"
#include "imgui.h"

void gui_scroll_bar(const char* id, float x, float y, float w, float h,
                    float content_height, float* scroll)
{
    if (content_height <= h)
        return;

    ImGui::SetCursorScreenPos(ImVec2(x, y));
    ImGui::InvisibleButton(id, ImVec2(w, h));

    int covered = gui_popup_layer(id, 0.f, 0.f, -1.f, 0.f);

    if (ImGui::IsItemActive() && !covered) {
        float my = ImGui::GetIO().MousePos.y;
        float frac = (my - y - h * 0.5f) / (h - h);
        if (frac < 0.f)
            frac = 0.f;
        if (frac > 1.f)
            frac = 1.f;
        *scroll = frac * (content_height - h);
    }

    float thumb_h = h * (h / content_height);
    float thumb_y = y + (*scroll / (content_height - h)) * (h - thumb_h);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImU32 lit = IM_COL32(128, 128, 128, 255);
    ImU32 dim = IM_COL32(40, 46, 34, 255);

    dl->AddRectFilled(ImVec2(x + 1.f, y + 1.f), ImVec2(x + w - 1.f, y + h - 1.f), dim);
    dl->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + 1.f), IM_COL32(0, 0, 0, 255));
    dl->AddRectFilled(ImVec2(x, y), ImVec2(x + 1.f, y + h), IM_COL32(0, 0, 0, 255));
    dl->AddRectFilled(ImVec2(x, y + h - 1.f), ImVec2(x + w, y + h), lit);
    dl->AddRectFilled(ImVec2(x + w - 1.f, y), ImVec2(x + w, y + h), lit);

    dl->AddRectFilled(ImVec2(x + 1.f, thumb_y + 1.f), ImVec2(x + w - 1.f, thumb_y + thumb_h - 1.f), IM_COL32(76, 88, 68, 255));
}
