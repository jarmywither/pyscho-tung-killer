#include "range_slider.h"
#include "../gui/popup_layer.h"
#include "imgui.h"

void gui_range_slider(const char* id, float x, float y, float w, float* v0, float* v1)
{
    const float nob_w = 8.f;
    const float nob_h = 14.f;
    const float track_h = 4.f;
    if (w < nob_w * 2.f)
        return;

    ImGui::SetCursorScreenPos(ImVec2(x, y));
    ImGui::InvisibleButton(id, ImVec2(w, nob_h));
    if (ImGui::IsItemActive() && !gui_popup_layer(id, 0.f, 0.f, -1.f, 0.f)) {
        float mx = ImGui::GetIO().MousePos.x;
        float pos = mx - x - nob_w * 0.5f;
        float len = w - nob_w;
        float t = pos / len;
        if (t < 0.f)
            t = 0.f;
        if (t > 1.f)
            t = 1.f;
        if (*v0 < *v1)
            *v0 = t;
        else
            *v1 = t;
    }

    float nx0 = (float)(int)(x + *v0 * (w - nob_w));
    float nx1 = (float)(int)(x + *v1 * (w - nob_w));
    float ty = y + (float)(int)((nob_h - track_h) * 0.5f);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImU32 lit = IM_COL32(128, 128, 128, 255);
    ImU32 dim = IM_COL32(40, 46, 34, 255);
    ImU32 blk = IM_COL32(0, 0, 0, 255);

    // Track segments: before nob0, between nobs, after nob1
    ImVec2 t0(x, ty);
    ImVec2 t1(x + w, ty + track_h);

    dl->AddRectFilled(ImVec2(t0.x + 1.f, t0.y + 1.f), ImVec2(t1.x - 1.f, t1.y - 1.f), dim);
    dl->AddRectFilled(t0, ImVec2(t1.x, t0.y + 1.f), blk);
    dl->AddRectFilled(t0, ImVec2(t0.x + 1.f, t1.y), blk);
    dl->AddRectFilled(ImVec2(t0.x, t1.y - 1.f), t1, lit);
    dl->AddRectFilled(ImVec2(t1.x - 1.f, t0.y), t1, lit);

    // Nob 0
    ImVec2 n00(nx0, y);
    ImVec2 n01(nx0 + nob_w, y + nob_h);
    dl->AddRectFilled(ImVec2(n00.x + 1.f, n00.y + 1.f), ImVec2(n01.x - 1.f, n01.y - 1.f), IM_COL32(76, 88, 68, 255));
    dl->AddRectFilled(n00, ImVec2(n01.x, n00.y + 1.f), lit);
    dl->AddRectFilled(n00, ImVec2(n00.x + 1.f, n01.y), lit);
    dl->AddRectFilled(ImVec2(n00.x, n01.y - 1.f), n01, dim);
    dl->AddRectFilled(ImVec2(n01.x - 1.f, n00.y), n01, dim);

    // Nob 1
    ImVec2 n10(nx1, y);
    ImVec2 n11(nx1 + nob_w, y + nob_h);
    dl->AddRectFilled(ImVec2(n10.x + 1.f, n10.y + 1.f), ImVec2(n11.x - 1.f, n11.y - 1.f), IM_COL32(76, 88, 68, 255));
    dl->AddRectFilled(n10, ImVec2(n11.x, n10.y + 1.f), lit);
    dl->AddRectFilled(n10, ImVec2(n10.x + 1.f, n11.y), lit);
    dl->AddRectFilled(ImVec2(n10.x, n11.y - 1.f), n11, dim);
    dl->AddRectFilled(ImVec2(n11.x - 1.f, n10.y), n11, dim);
}
