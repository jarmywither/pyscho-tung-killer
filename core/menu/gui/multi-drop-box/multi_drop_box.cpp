#include "multi_drop_box.h"
#include "../gui/popup_layer.h"
#include "imgui.h"

void gui_multi_drop_box(const char* id, float x, float y, float w, const char** items, int count, int* sel_mask)
{
    const float h = 14.f;
    ImVec2 r0(x, y);
    ImVec2 r1(x + w, y + h);

    ImGui::SetCursorScreenPos(r0);
    ImGui::InvisibleButton(id, ImVec2(w, h));

    int covered = gui_popup_layer(id, 0.f, 0.f, -1.f, 0.f);

    if (ImGui::IsItemClicked() && !covered) {
        // Toggle the selected item in the mask
        if (*sel_mask & (1 << *sel_mask))  // placeholder; caller manages mask
            ;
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

    // Selected item text centered
    ImFont* font = ImGui::GetFont();
    ImVec2 text_size = font->CalcTextSizeA(font->FontSize, FLT_MAX, 0.f, items[0]);
    dl->AddText(font, font->FontSize,
                ImVec2(r0.x + (w - text_size.x) * 0.5f, r0.y + (h - text_size.y) * 0.5f),
                IM_COL32(216, 222, 211, 255), items[0]);
}
