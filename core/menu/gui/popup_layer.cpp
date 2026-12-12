#include "popup_layer.h"
#include "imgui.h"
#include "imgui_internal.h"

int gui_popup_layer(const char* id, float x, float y, float w, float h)
{
    ImGuiContext& g = *GImGui;
    ImGuiID popup_id = ImGui::GetID(id);

    /* Is there a popup currently open with this id? */
    bool is_open = false;
    for (ImGuiPopupData& popup_data : g.OpenPopupStack) {
        if (popup_data.PopupId == popup_id) {
            is_open = true;
            break;
        }
    }

    if (!is_open)
        return 0;

    /* Find the popup window */
    ImGuiWindow* popup_window = nullptr;
    for (ImGuiWindow* window : g.Windows) {
        if (window->PopupId == popup_id && window->WasActive) {
            popup_window = window;
            break;
        }
    }

    if (!popup_window)
        return 0;

    /* If no rect specified, just track id-level coverage */
    if (w < 0.f || h < 0.f) {
        return 1;
    }

    /* Check if mouse is over the popup rect */
    ImVec2 mouse = ImGui::GetIO().MousePos;
    ImVec2 p0(x, y);
    ImVec2 p1(x + w, y + h);

    if (mouse.x >= p0.x && mouse.x < p1.x && mouse.y >= p0.y && mouse.y < p1.y) {
        return 1;
    }

    return 0;
}
