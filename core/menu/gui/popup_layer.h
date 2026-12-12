#pragma once

/* Popup z-order manager: returns nonzero if a popup with `id` is currently open
   at (x, y, w, h), blocking input behind it. When w/h are negative, only the id
   is tracked (used for widgets that don't draw an actual popup rect). */
int gui_popup_layer(const char* id, float x, float y, float w, float h);
