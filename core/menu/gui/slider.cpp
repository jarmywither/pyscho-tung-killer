#include "slider.h"
#include "../gui/popup_layer.h"
#include "imgui.h"

void gui_slider(const char* id, float x, float y, float w, float* v)
{
    const float nob_w = 8.f;
    const float nob_h = 14.f;
    const float track_h = 4.f;
    if (w < nob_w)
        return;
    if (*v < 0.f)
        *v = 0.f;
    if (*v > 1.f)
        *v = 1.f;

    ImGui::SetCursorScreenPos(ImVec2(x, y));
    ImGui::InvisibleButton(id, ImVec2(w, nob_h));
    if (ImGui::IsItemActive() && !gui_popup_layer(id, 0.f, 0.f, -1.f, 0.f)) {
        float t = (ImGui::GetIO().MousePos.x - x - nob_w * 0.5f) / (w - nob_w);
        if (t < 0.f)
            t = 0.f;
        if (t > 1.f)
            t = 1.f;
        *v = t;
    }

    float nx = (float)(int)(x + *v * (w - nob_w));
    float ty = y + (float)(int)((nob_h - track_h) * 0.5f);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImU32 lit = IM_COL32(128, 128, 128, 255);
    ImU32 dim = IM_COL32(40, 46, 34, 255);
    ImU32 blk = IM_COL32(0, 0, 0, 255);
    ImVec2 t0(x, ty);
    ImVec2 t1(x + w, ty + track_h);
    dl->AddRectFilled(ImVec2(t0.x + 1.f, t0.y + 1.f), ImVec2(t1.x - 1.f, t1.y - 1.f), dim);
    dl->AddRectFilled(t0, ImVec2(t1.x, t0.y + 1.f), blk);
    dl->AddRectFilled(t0, ImVec2(t0.x + 1.f, t1.y), blk);
    dl->AddRectFilled(ImVec2(t0.x, t1.y - 1.f), t1, lit);
    dl->AddRectFilled(ImVec2(t1.x - 1.f, t0.y), t1, lit);
    ImVec2 n0(nx, y);
    ImVec2 n1(nx + nob_w, y + nob_h);
    dl->AddRectFilled(ImVec2(n0.x + 1.f, n0.y + 1.f), ImVec2(n1.x - 1.f, n1.y - 1.f), IM_COL32(76, 88, 68, 255));
    dl->AddRectFilled(n0, ImVec2(n1.x, n0.y + 1.f), lit);
    dl->AddRectFilled(n0, ImVec2(n0.x + 1.f, n1.y), lit);
    dl->AddRectFilled(ImVec2(n0.x, n1.y - 1.f), n1, dim);
    dl->AddRectFilled(ImVec2(n1.x - 1.f, n0.y), n1, dim);
}
