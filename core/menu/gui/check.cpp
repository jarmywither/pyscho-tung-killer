#include "check.h"
#include "../gui/popup_layer.h"
#include "imgui.h"

void gui_check_box(const char* id, float x, float y, int* on)
{
    const float sz = 14.f;
    ImVec2 r0(x, y);
    ImVec2 r1(x + sz, y + sz);

    ImGui::SetCursorScreenPos(r0);
    ImGui::InvisibleButton(id, ImVec2(sz, sz));

    int hit = ImGui::IsItemHovered();
    int covered = gui_popup_layer(id, 0.f, 0.f, -1.f, 0.f);

    if (ImGui::IsItemClicked() && !covered) {
        *on = !*on;
    }

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImU32 lit = IM_COL32(128, 128, 128, 255);
    ImU32 dim = IM_COL32(40, 46, 34, 255);
    ImU32 blk = IM_COL32(0, 0, 0, 255);
    ImU32 fill = IM_COL32(58, 66, 51, 255);

    dl->AddRectFilled(ImVec2(r0.x + 1.f, r0.y + 1.f), ImVec2(r1.x - 1.f, r1.y - 1.f), fill);
    dl->AddRectFilled(r0, ImVec2(r1.x, r0.y + 1.f), blk);
    dl->AddRectFilled(r0, ImVec2(r0.x + 1.f, r1.y), blk);
    dl->AddRectFilled(ImVec2(r0.x, r1.y - 1.f), r1, lit);
    dl->AddRectFilled(ImVec2(r1.x - 1.f, r0.y), r1, lit);

    if (*on) {
        dl->AddRectFilled(ImVec2(r0.x + 3.f, r0.y + 3.f), ImVec2(r1.x - 3.f, r1.y - 3.f), IM_COL32(196, 181, 80, 255));
        dl->AddRectFilled(ImVec2(r0.x + 3.f, r0.y + 3.f), ImVec2(r1.x - 3.f, r0.y + 4.f), lit);
        dl->AddRectFilled(ImVec2(r0.x + 3.f, r0.y + 3.f), ImVec2(r0.x + 4.f, r1.y - 3.f), lit);
        dl->AddRectFilled(ImVec2(r0.x + 3.f, r1.y - 4.f), ImVec2(r1.x - 3.f, r1.y - 3.f), dim);
        dl->AddRectFilled(ImVec2(r1.x - 4.f, r0.y + 3.f), ImVec2(r1.x - 3.f, r1.y - 3.f), dim);
    }
}
