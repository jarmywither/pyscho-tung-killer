#pragma once

/* 128x128 avatar texture + D3D11 draw. Draws an avatar texture at (x,y) with
   the given size. Returns true if the texture is ready. */
bool gui_avatar_draw(int texture_id, float x, float y, float size);
