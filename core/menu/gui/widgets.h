#pragma once

/* Gui-style widget bridge for rep-cs2 menu.
   These wrap the custom-drawn gui widgets (child, check, color, drop_box,
   slider, range_slider, value_box, grip, close, scroll, popup_layer, avatar)
   and bind them to rep-cs2 config variables via GET_VARIABLE. */

#include "../config/variables.h"
#include "child.h"
#include "check.h"
#include "color.h"
#include "drop-box/drop_box.h"
#include "multi-drop-box/multi_drop_box.h"
#include "range-slider/range_slider.h"
#include "slider.h"
#include "value-box/value_box.h"
#include "grip.h"
#include "close.h"
#include "scroll.h"
#include "popup_layer.h"

/* Bodypart selector: a unified selector used across all features.
   Draws a row of bodypart toggle buttons; returns the currently selected index. */
int gui_bodypart_selector(const char* id, float x, float y, float w,
                          int* selector, int* mask, const char** names, int count);

/* Playerlist window: port of gui/source btns.cpp. Custom window with tabs,
   avatar list, ping/ram/cpu, and detail card. */
void gui_playerlist_window(float x, float y, bool* opened);
