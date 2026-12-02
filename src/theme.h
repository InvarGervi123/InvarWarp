#ifndef INVAR_THEME_H
#define INVAR_THEME_H

#include "warp.h"

#define COLOR_PANEL   0x111A42L
#define COLOR_SURFACE 0x242744L
#define COLOR_TILE    0x2B4059L
#define COLOR_HOVER   0x484B6CL
#define COLOR_EDGE    0x566581L
#define COLOR_TEXT    0xF4F7FBL
#define COLOR_MUTED   0xB2BED0L
#define COLOR_ACCENT  0x8ADCCFL
#define COLOR_INK     0x142C2AL

RECTL box(LONG x, LONG y, LONG width, LONG height);
BOOL hit(RECTL rect, LONG x, LONG y);
void theme_font(HWND window);
void theme_begin(HPS ps);
void theme_fill(HPS ps, RECTL rect, LONG color);
void theme_round(HPS ps, RECTL rect, LONG radius, LONG color);
void theme_text(HPS ps, RECTL rect, const char *text, LONG color, ULONG align);
void theme_icon(HPS ps, Icon icon, LONG x, LONG y, LONG color);

#endif
