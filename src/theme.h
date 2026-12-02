#ifndef INVAR_THEME_H
#define INVAR_THEME_H

#include "warp.h"

typedef struct {
    LONG panel, surface, tile, hover, edge, text, muted, accent, ink;
} Palette;

extern const Palette *theme_palette;
#define COLOR_PANEL   (theme_palette->panel)
#define COLOR_SURFACE (theme_palette->surface)
#define COLOR_TILE    (theme_palette->tile)
#define COLOR_HOVER   (theme_palette->hover)
#define COLOR_EDGE    (theme_palette->edge)
#define COLOR_TEXT    (theme_palette->text)
#define COLOR_MUTED   (theme_palette->muted)
#define COLOR_ACCENT  (theme_palette->accent)
#define COLOR_INK     (theme_palette->ink)

void theme_select(BOOL light);
RECTL box(LONG x, LONG y, LONG width, LONG height);
BOOL hit(RECTL rect, LONG x, LONG y);
void theme_font(HWND window);
void theme_begin(HPS ps);
void theme_fill(HPS ps, RECTL rect, LONG color);
void theme_round(HPS ps, RECTL rect, LONG radius, LONG color);
void theme_text(HPS ps, RECTL rect, const char *text, LONG color, ULONG align);
void theme_icon(HPS ps, Icon icon, LONG x, LONG y, LONG color);
void theme_chip(HPS ps, RECTL rect, const char *label, BOOL selected);

#endif
