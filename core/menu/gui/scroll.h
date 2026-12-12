#pragma once

/* Custom scroll bar: draw thumb track and return scroll fraction. */
void gui_scroll_bar(const char* id, float x, float y, float w, float h,
                    float content_height, float* scroll);
