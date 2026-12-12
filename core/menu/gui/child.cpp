#include "child.h"
#include "../gui/popup_layer.h"
#include "imgui.h"

bool gui_child_begin(const char* id, float x, float y, float w, float h)
{
    ImGui::SetCursorScreenPos(ImVec2(x, y));
    ImGui::BeginChild(id, ImVec2(w, h), false,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
                          ImGuiWindowFlags_NoBackground);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 p0(x, y);
    ImVec2 p1(x + w, y + h);

    // Bevels matching gui.zip: 1px light top/left, shadow bottom/right
    ImU32 light = IM_COL32(128, 128, 128, 255);
    ImU32 shadow = IM_COL32(40, 46, 34, 255);
    dl->AddRectFilled(p0, ImVec2(p1.x, p0.y + 1.f), light);
    dl->AddRectFilled(p0, ImVec2(p0.x + 1.f, p1.y), light);
    dl->AddRectFilled(ImVec2(p0.x, p1.y - 1.f), p1, shadow);
    dl->AddRectFilled(ImVec2(p1.x - 1.f, p0.y), p1, shadow);

    return true;
}

void gui_child_end(void)
{
    ImGui::EndChild();
}
