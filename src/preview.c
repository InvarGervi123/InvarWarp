#include "warp.h"
#include "text.h"

enum { PREVIEW_WIDTH = 78, PREVIEW_HEIGHT = 51 };

static BOOL unobscured(Shell *shell, HWND window, const SWP *frame)
{
    HWND above;
    SWP other;
    int safety = 0;
    if (!WinIsWindowVisible(window) || frame->x < 0 || frame->y < 0 || frame->cx < 30 || frame->cy < 30 ||
        frame->x + frame->cx > shell->width || frame->y + frame->cy > shell->height)
        return FALSE;
    for (above = WinQueryWindow(window, QW_PREV); above && safety++ < 512; above = WinQueryWindow(above, QW_PREV)) {
        if (WinIsWindowVisible(above) && WinQueryWindowPos(above, &other) &&
            other.cx > 0 && other.cy > 0 &&
            other.x < frame->x + frame->cx && other.x + other.cx > frame->x &&
            other.y < frame->y + frame->cy && other.y + other.cy > frame->y)
            return FALSE;
    }
    return !above;
}

void preview_clear(Shell *shell)
{
    if (shell->preview_ps)
        GpiSetBitmap(shell->preview_ps, NULLHANDLE);
    if (shell->preview_bitmap)
        GpiDeleteBitmap(shell->preview_bitmap);
    if (shell->preview_ps)
        GpiDestroyPS(shell->preview_ps);
    if (shell->preview_dc)
        DevCloseDC(shell->preview_dc);
    shell->preview_bitmap = NULLHANDLE;
    shell->preview_ps = NULLHANDLE;
    shell->preview_dc = NULLHANDLE;
    shell->preview_window = NULLHANDLE;
}

static BOOL copy_preview(Shell *shell, HPS screen, const SWP *position)
{
    SIZEL size;
    BITMAPINFOHEADER2 format;
    LONG caps[2];
    POINTL points[4];
    HDC source = GpiQueryDevice(screen);
    if (!source || !DevQueryCaps(source, CAPS_COLOR_PLANES, 2, caps))
        return FALSE;
    shell->preview_dc = DevOpenDC(shell->anchor, OD_MEMORY, "*", 0, NULL, source);
    if (!shell->preview_dc)
        return FALSE;
    size.cx = PREVIEW_WIDTH;
    size.cy = PREVIEW_HEIGHT;
    shell->preview_ps = GpiCreatePS(shell->anchor, shell->preview_dc, &size, PU_PELS | GPIT_MICRO | GPIA_ASSOC);
    if (!shell->preview_ps)
        return FALSE;
    bytes_zero(&format, sizeof(format));
    format.cbFix = sizeof(format);
    format.cx = PREVIEW_WIDTH;
    format.cy = PREVIEW_HEIGHT;
    format.cPlanes = (USHORT)caps[0];
    format.cBitCount = (USHORT)caps[1];
    shell->preview_bitmap = GpiCreateBitmap(shell->preview_ps, &format, 0, NULL, NULL);
    if (shell->preview_bitmap == HBM_ERROR) {
        shell->preview_bitmap = NULLHANDLE;
        return FALSE;
    }
    if (!shell->preview_bitmap || GpiSetBitmap(shell->preview_ps, shell->preview_bitmap) == HBM_ERROR)
        return FALSE;
    points[0].x = points[0].y = 0;
    points[1].x = PREVIEW_WIDTH;
    points[1].y = PREVIEW_HEIGHT;
    points[2].x = position->x;
    points[2].y = position->y;
    points[3].x = position->x + position->cx;
    points[3].y = position->y + position->cy;
    return GpiBitBlt(shell->preview_ps, screen, 4, points, ROP_SRCCOPY, BBO_IGNORE) != GPI_ERROR;
}

void preview_capture(Shell *shell)
{
    int i;
    for (i = 0; i < shell->task_count; ++i) {
        const Task *task = &shell->tasks[i];
        SWP position;
        HPS screen;
        if (task->workspace != shell->workspace || task->minimized ||
            !task_frame(shell, task->entry, task->window, &position) ||
            !unobscured(shell, task->window, &position))
            continue;
        screen = WinGetScreenPS(HWND_DESKTOP);
        if (!screen)
            return;
        if (copy_preview(shell, screen, &position))
            shell->preview_window = task->window;
        WinReleasePS(screen);
        if (!shell->preview_window)
            preview_clear(shell);
        return;
    }
}

BOOL preview_draw(const Shell *shell, HPS target, HWND window, RECTL rect)
{
    POINTL points[3];
    if (!shell->preview_ps || window != shell->preview_window)
        return FALSE;
    points[0].x = rect.xLeft;
    points[0].y = rect.yBottom;
    points[1].x = rect.xRight;
    points[1].y = rect.yTop;
    points[2].x = points[2].y = 0;
    return GpiBitBlt(target, shell->preview_ps, 3, points, ROP_SRCCOPY, BBO_IGNORE) != GPI_ERROR;
}
