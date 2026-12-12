#pragma once

/* Loads the gui's fonts from the embedded assets. Call once before drawing. */
void gui_fonts_init(void);

/* Returns a font handle suitable for the given size. Index 0 = regular, 1 = bold. */
void* gui_font_get(int index);
