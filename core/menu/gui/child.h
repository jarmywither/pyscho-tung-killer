#pragma once

/* Opens a gui-styled child region with custom frame bevels. Returns true while
   visible; call gui_child_end() when done. */
bool gui_child_begin(const char* id, float x, float y, float w, float h);
void gui_child_end(void);
