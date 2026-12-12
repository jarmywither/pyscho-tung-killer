#pragma once

// Thin pointer adapters for the supplied gui.zip demo widgets. Feature pages
// keep their existing settings and conditional layout; the demo's custom
// ImGui widget painters live in ext/imgui/imgui_widgets.cpp.
#include "../config/config.h"
#include "../config/variables.h"
#include "../input/key_bind_t.h"
#include "../../ext/imgui/imgui.h"

#include <cstdint>
#include <cstdio>
#include <functional>
#include <vector>

inline bool g_gui_demo_style = false;

namespace menu_widgets {

// Layout callbacks retained for the existing page/group helpers. They do not
// own feature state or add a second navigation/config model.
struct frame_state {
    int column = 0;
    void start() {}
    void refresh_pointer_indices() {}
    void select(int, int) {}
    void begin_section(int, int, const char*) {}
    void end_section() {}
};
inline frame_state& state() { static frame_state value; return value; }

template<class Draw>
inline bool transient(const char*, Draw&& draw) { return draw(); }
template<class Draw>
inline bool custom(const char*, std::uint32_t, Draw&& draw) { return draw(); }

inline bool checkbox(const char* label, bool* value) {
    return value && ImGui::Checkbox(label, value);
}
inline bool checkbox(const char* label, std::uint32_t variable) {
    return ImGui::Checkbox(label, &g_config.get<bool>(variable));
}
inline bool slider_float(const char* label, float* value, float min, float max, const char* format = "%.3f",
                         ImGuiSliderFlags flags = 0) {
    return value && ImGui::SliderFloat(label, value, min, max, format, flags);
}
inline bool slider_float(const char* label, std::uint32_t variable, float min, float max, const char* format = "%.3f",
                         ImGuiSliderFlags flags = 0) {
    return ImGui::SliderFloat(label, &g_config.get<float>(variable), min, max, format, flags);
}

// Paired interval control adapted from gui.zip's range slider. It uses the
// project's normal row frame and active accent, while keeping the two endpoints
// in the feature's existing variables (no demo-specific state/config keys).
inline bool range_slider_float(const char* label, float* lower, float* upper,
                               float lower_min, float lower_max, float upper_min, float upper_max,
                               const char* value_format = "%.1f – %.1f") {
    if (!lower || !upper || !(lower_max > lower_min) || !(upper_max > upper_min))
        return false;

    const float min = ImMin(lower_min, upper_min);
    const float max = ImMax(lower_max, upper_max);
    *lower = ImClamp(*lower, lower_min, lower_max);
    *upper = ImClamp(*upper, upper_min, upper_max);
    if (*lower > *upper)
        *lower = ImClamp(*upper, lower_min, lower_max);

    ImGui::PushID(label);
    char values[96]{};
    std::snprintf(values, sizeof(values), value_format, static_cast<double>(*lower), static_cast<double>(*upper));
    ImGui::Label("%s: %s", label, values);

    const float x = ImGui::GetRowFrameLeft();
    const float width = ImGui::GetRowFrameWidth();
    const float height = 16.f;
    const float y = ImGui::GetCursorScreenPos().y;
    const ImVec2 origin(x, y);
    ImGui::SetCursorScreenPos(origin);
    ImGui::InvisibleButton("##range slider", ImVec2(width, height));

    constexpr float knob_w = 8.f;
    const float span = ImMax(1.f, width - knob_w);
    const auto to_t = [=](float value) { return ImSaturate((value - min) / (max - min)); };
    const float t0 = to_t(*lower);
    const float t1 = to_t(*upper);
    bool changed = false;
    static int active_handle = 0;
    if (ImGui::IsItemActivated()) {
        const float mouse_x = ImGui::GetIO().MousePos.x;
        const float p0 = x + t0 * span + knob_w * 0.5f;
        const float p1 = x + t1 * span + knob_w * 0.5f;
        active_handle = ImAbs(mouse_x - p0) <= ImAbs(mouse_x - p1) ? 0 : 1;
    }
    if (ImGui::IsItemActive()) {
        const float next_t = ImSaturate((ImGui::GetIO().MousePos.x - x - knob_w * 0.5f) / span);
        const float next = min + next_t * (max - min);
        if (active_handle == 0)
            *lower = ImClamp(next, lower_min, ImMin(lower_max, *upper));
        else
            *upper = ImClamp(next, ImMax(upper_min, *lower), upper_max);
        changed = true;
    }

    ImDrawList* draw = ImGui::GetWindowDrawList();
    const float track_y = y + (height - 4.f) * 0.5f;
    const ImVec2 track_min(x, track_y), track_max(x + width, track_y + 4.f);
    const ImU32 shadow = ImGui::GetColorU32(ImGuiCol_BorderShadow);
    const ImU32 edge = ImGui::GetColorU32(ImGuiCol_Border);
    const ImU32 track = ImGui::GetColorU32(ImGuiCol_FrameBg);
    const ImU32 fill = ImGui::GetColorU32(ImGuiCol_Accent);
    draw->AddRectFilled(track_min, track_max, shadow);
    draw->AddRectFilled(ImVec2(track_min.x + 1.f, track_min.y + 1.f), ImVec2(track_max.x - 1.f, track_max.y - 1.f), track);
    const float knob0_x = x + to_t(*lower) * span;
    const float knob1_x = x + to_t(*upper) * span;
    if (knob1_x > knob0_x + knob_w)
        draw->AddRectFilled(ImVec2(knob0_x + knob_w, track_y + 1.f), ImVec2(knob1_x, track_y + 3.f), fill);
    for (int i = 0; i < 2; ++i) {
        const float knob_x = i == 0 ? knob0_x : knob1_x;
        const ImVec2 knob_min(knob_x, y + 1.f), knob_max(knob_x + knob_w, y + height - 1.f);
        draw->AddRectFilled(knob_min, knob_max, edge);
        draw->AddRectFilled(ImVec2(knob_min.x + 1.f, knob_min.y + 1.f), ImVec2(knob_max.x - 1.f, knob_max.y - 1.f), track);
    }
    ImGui::PopID();
    return changed;
}
inline bool slider_int(const char* label, int* value, int min, int max, const char* format = "%d",
                       ImGuiSliderFlags flags = 0, bool underneath = true) {
    return value && ImGui::SliderInt(label, value, min, max, format, flags, underneath);
}
inline bool slider_int(const char* label, std::uint32_t variable, int min, int max, const char* format = "%d",
                       ImGuiSliderFlags flags = 0, bool underneath = true) {
    return ImGui::SliderInt(label, &g_config.get<int>(variable), min, max, format, flags, underneath);
}
inline bool keybind(const char* label, key_bind_t* value, bool has_style = true) {
    return value && ImGui::Keybind(label, value, has_style);
}
inline bool keybind(const char* label, std::uint32_t variable, bool has_style = true) {
    return ImGui::Keybind(label, &g_config.get<key_bind_t>(variable), has_style);
}
inline bool color(const char* label, c_color* value, ImGuiColorEditFlags flags = 0, int slot = 0) {
    return value && ImGui::ColorEdit4(label, value, flags, slot);
}
inline bool color(const char* label, std::uint32_t variable, ImGuiColorEditFlags flags = 0, int slot = 0) {
    return ImGui::ColorEdit4(label, &g_config.get<c_color>(variable), flags, slot);
}
inline bool color(const char* label, float value[4], ImGuiColorEditFlags flags = 0, int slot = 0) {
    return value && ImGui::ColorEdit4(label, value, flags, slot);
}
inline bool combo(const char* label, int* value, const char* zero_separated, int height = -1) {
    return value && ImGui::Combo(label, value, zero_separated, height);
}
inline bool combo(const char* label, std::uint32_t variable, const char* zero_separated, int height = -1) {
    return ImGui::Combo(label, &g_config.get<int>(variable), zero_separated, height);
}
inline bool combo(const char* label, int* value, const char* const items[], int count, int height = -1) {
    return value && ImGui::Combo(label, value, items, count, height);
}
inline bool combo(const char* label, std::uint32_t variable, const char* const items[], int count, int height = -1) {
    return ImGui::Combo(label, &g_config.get<int>(variable), items, count, height);
}
inline bool combo(const char* label, int* value, bool (*getter)(void*, int, const char**), void* data, int count, int height = -1) {
    return value && ImGui::Combo(label, value, getter, data, count, height);
}
inline bool combo(const char* label, std::uint32_t variable, bool (*getter)(void*, int, const char**), void* data,
                  int count, int height = -1) {
    return ImGui::Combo(label, &g_config.get<int>(variable), getter, data, count, height);
}
inline bool multiselect(const char* label, std::vector<bool>& values, const std::vector<const char*>& items, int count,
                        bool underneath = true) {
    return ImGui::MultiCombo(label, values, items, count, underneath);
}
inline bool multiselect(const char* label, std::uint32_t variable, const std::vector<const char*>& items, int count,
                        bool underneath = true) {
    return ImGui::MultiCombo(label, g_config.get<std::vector<bool>>(variable), items, count, underneath);
}

} // namespace menu_widgets
