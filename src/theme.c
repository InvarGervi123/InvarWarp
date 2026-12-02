#include "theme.h"

static const Palette dark = {0x111A42L, 0x242744L, 0x2B4059L, 0x484B6CL, 0x566581L,
                             0xF4F7FBL, 0xB2BED0L, 0x8ADCCFL, 0x142C2AL};
static const Palette light = {0xF0F4FFL, 0xD5DBFFL, 0xFFFFFFL, 0xD5DBFFL, 0x8093AAL,
                              0x17244EL, 0x44546BL, 0x2B6D55L, 0xFFFFFFL};
const Palette *theme_palette = &dark;

void theme_select(BOOL active_light)
{
    theme_palette = active_light ? &light : &dark;
}

RECTL box(LONG x, LONG y, LONG width, LONG height)
{
    RECTL rect;
    rect.xLeft = x;
    rect.yBottom = y;
    rect.xRight = x + width;
    rect.yTop = y + height;
    return rect;
}

BOOL hit(RECTL rect, LONG x, LONG y)
{
    return x >= rect.xLeft && x < rect.xRight && y >= rect.yBottom && y < rect.yTop;
}

void theme_font(HWND window)
{
    static char font[] = "9.WarpSans";
    WinSetPresParam(window, PP_FONTNAMESIZE, sizeof(font), font);
}

void theme_begin(HPS ps)
{
    GpiCreateLogColorTable(ps, LCOL_PURECOLOR, LCOLF_RGB, 0, 0, NULL);
}

void theme_fill(HPS ps, RECTL rect, LONG color)
{
    if (rect.xRight > rect.xLeft && rect.yTop > rect.yBottom)
        WinFillRect(ps, &rect, color);
}

void theme_round(HPS ps, RECTL rect, LONG radius, LONG color)
{
    POINTL points[2];
    if (rect.xRight <= rect.xLeft || rect.yTop <= rect.yBottom)
        return;
    points[0].x = rect.xLeft;
    points[0].y = rect.yBottom;
    points[1].x = rect.xRight - 1;
    points[1].y = rect.yTop - 1;
    GpiSetColor(ps, color);
    GpiMove(ps, &points[0]);
    GpiBox(ps, DRO_FILL, &points[1], radius, radius);
}

void theme_text(HPS ps, RECTL rect, const char *text, LONG color, ULONG align)
{
    WinDrawText(ps, -1, (PSZ)text, &rect, color, 0, DT_VCENTER | align);
}

void theme_chip(HPS ps, RECTL rect, const char *label, BOOL selected)
{
    theme_round(ps, rect, 8, selected ? COLOR_ACCENT : COLOR_SURFACE);
    theme_text(ps, rect, label, selected ? COLOR_INK : COLOR_TEXT, DT_CENTER);
}

static void stroke(HPS ps, LONG x, LONG y, LONG dx, LONG dy, LONG color)
{
    POINTL start, end;
    start.x = x;
    start.y = y;
    end.x = x + dx;
    end.y = y + dy;
    GpiSetColor(ps, color);
    GpiMove(ps, &start);
    GpiLine(ps, &end);
}

void theme_icon(HPS ps, Icon icon, LONG x, LONG y, LONG color)
{
    int row, column;
    switch (icon) {
    case ICON_APPS:
        for (row = 0; row < 3; ++row)
            for (column = 0; column < 3; ++column)
                theme_fill(ps, box(x + 1 + column * 5, y + 1 + row * 5, 3, 3), color);
        break;
    case ICON_TASKS:
        theme_round(ps, box(x + 4, y + 4, 12, 11), 3, color);
        theme_fill(ps, box(x + 6, y + 6, 8, 7), COLOR_SURFACE);
        theme_round(ps, box(x, y, 12, 11), 3, color);
        theme_fill(ps, box(x + 2, y + 2, 8, 7), COLOR_SURFACE);
        break;
    case ICON_EDITOR:
        theme_round(ps, box(x + 2, y, 12, 16), 3, color);
        for (row = 0; row < 3; ++row)
            theme_fill(ps, box(x + 5, y + 4 + row * 3, 6, 1), COLOR_INK);
        break;
    case ICON_TERMINAL:
        theme_round(ps, box(x, y + 1, 16, 14), 3, color);
        stroke(ps, x + 4, y + 11, 3, -3, COLOR_INK);
        stroke(ps, x + 7, y + 8, -3, -3, COLOR_INK);
        stroke(ps, x + 9, y + 5, 3, 0, COLOR_INK);
        break;
    case ICON_FOLDER:
        theme_round(ps, box(x + 1, y + 2, 14, 10), 3, color);
        theme_round(ps, box(x + 1, y + 9, 7, 5), 3, color);
        break;
    case ICON_SETTINGS:
        for (row = 0; row < 3; ++row) {
            theme_fill(ps, box(x + 1, y + 3 + row * 4, 14, 1), color);
            theme_fill(ps, box(x + 4 + (row % 2) * 5, y + 2 + row * 4, 3, 3), color);
        }
        break;
    case ICON_DESKTOP:
        theme_round(ps, box(x, y + 4, 16, 11), 3, color);
        theme_fill(ps, box(x + 2, y + 6, 12, 7), COLOR_INK);
        theme_fill(ps, box(x + 5, y + 1, 6, 2), color);
        break;
    case ICON_BELL:
        theme_round(ps, box(x + 4, y + 5, 8, 10), 4, color);
        theme_fill(ps, box(x + 2, y + 4, 12, 2), color);
        theme_fill(ps, box(x + 7, y + 1, 2, 2), color);
        break;
    }
}
