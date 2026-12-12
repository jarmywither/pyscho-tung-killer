#include "close.h"
#include "../gui/popup_layer.h"
#include "imgui.h"

bool gui_close_button(const char* id, float x, float y, float size)
{
    ImVec2 r0(x, y);
    ImVec2 r1(x + size, y + size);

    ImGui::SetCursorScreenPos(r0);
    ImGui::InvisibleButton(id, ImVec2(size, size));

    bool clicked = ImGui::IsItemClicked() && !gui_popup_layer(id, 0.f, 0.f, -1.f, 0.f);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImU32 base = IM_COL32(76, 88, 68, 255);
    ImU32 light = IM_COL32(128, 128, 128, 255);
    ImU32 shadow = IM_COL32(40, 46, 34, 255);

    dl->AddRectFilled(r0, r1, base);
    dl->AddRectFilled(r0, ImVec2(r1.x, r0.y + 1.f), light);
    dl->AddRectFilled(r0, ImVec2(r0.x + 1.f, r1.y), light);
    dl->AddRectFilled(ImVec2(r0.x, r1.y - 1.f), r1, shadow);
    dl->AddRectFilled(ImVec2(r1.x - 1.f, r0.y), r1, shadow);

    static constexpr const char* x_pixels[9] = {
        "##.....##", "###...###", ".###.###.", "..#####..", "...###...",
        "..#####..", ".###.###.", "###...###", "##.....##"
    };
    float px = size / 9.f;
    for (int row = 0; row < 9; ++row)
        for (int col = 0; col < 9; ++col)
            if (x_pixels[row][col] == '#') {
                ImVec2 p(r0.x + 7.f + static_cast<float>(col) * px,
                         r0.y + 7.f + static_cast<float>(row) * px);
                dl->AddRectFilled(p, ImVec2(p.x + 1.f, p.y + 1.f), IM_COL32(128, 145, 136, 255));
            }

    return clicked;
}
