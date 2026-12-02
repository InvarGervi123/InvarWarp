#include "theme.h"
#include "text.h"

#define DESKTOP_CLASS "InvarWarpDesktop"

enum { DOCK_ACTIVITIES, DOCK_FILES, DOCK_TERMINAL, DOCK_SETTINGS, DOCK_SIZE };

static RECTL dock_item(Shell *shell, int item)
{
    return box((shell->width - DOCK_SIZE * 91) / 2 + item * 91, 21, 85, 42);
}

static RECTL workspace_item(int item)
{
    return box(40 + item * 37, 105, 31, 25);
}

void shell_refresh(Shell *shell)
{
    HWND windows[5];
    int i;
    windows[0] = shell->desktop;
    windows[1] = shell->panel;
    windows[2] = shell->overview;
    windows[3] = shell->files;
    windows[4] = shell->settings;
    for (i = 0; i < 5; ++i)
        if (windows[i])
            WinInvalidateRect(windows[i], NULL, FALSE);
}

static void desktop_widgets(Shell *shell, HPS ps)
{
    char disk[40], clock[14], number[2], *end;
    ULONG drive = 0, mb;
    FSALLOCATE allocation;
    DATETIME now;
    int i;
    theme_round(ps, box(28, 90, 198, 146), 16, COLOR_SURFACE);
    theme_text(ps, box(40, 203, 172, 22), "Desktop", COLOR_TEXT, DT_LEFT);
    if (DosGetDateTime(&now) == 0 && now.hours < 24 && now.minutes < 60) {
        end = text_decimal(clock, now.hours, 2);
        *end++ = ':';
        text_decimal(end, now.minutes, 2);
        theme_text(ps, box(40, 176, 170, 22), clock, COLOR_ACCENT, DT_LEFT);
    }
    if (DosQuerySysInfo(QSV_BOOT_DRIVE, QSV_BOOT_DRIVE, &drive, sizeof(drive)) == 0 &&
        DosQueryFSInfo(drive, FSIL_ALLOC, &allocation, sizeof(allocation)) == 0) {
        mb = (allocation.cUnitAvail / 1024) * allocation.cSectorUnit * allocation.cbSector / 1024;
        end = text_decimal(disk, mb, 1);
        text_copy(end, " MB free on boot drive", sizeof(disk) - (end - disk));
        theme_text(ps, box(40, 153, 172, 22), disk, COLOR_MUTED, DT_LEFT);
    }
    number[1] = '\0';
    for (i = 0; i < WORKSPACE_COUNT; ++i) {
        number[0] = (char)('1' + i);
        theme_chip(ps, workspace_item(i), number, shell->workspace == i);
    }
}

static void draw_desktop(Shell *shell)
{
    static const char *const labels[] = {"Activities", "Files", "Terminal", "Settings"};
    static const Icon icons[] = {ICON_APPS, ICON_FOLDER, ICON_TERMINAL, ICON_SETTINGS};
    HPS ps = WinBeginPaint(shell->desktop, NULLHANDLE, NULL);
    LONG width = shell->width, height = shell->height - PANEL_HEIGHT - 24;
    int i;

    theme_begin(ps);
    theme_fill(ps, box(0, 0, width, height), COLOR_PANEL);
    theme_round(ps, box(width / 2 - 24, height / 2 - 10, width, height), 190, COLOR_SURFACE);
    theme_round(ps, box(width / 2 + 70, height / 2 - 82, width, height), 170, COLOR_TILE);
    theme_round(ps, box(width / 2 + 167, height / 2 - 138, width, height), 150, COLOR_HOVER);
    theme_round(ps, box(width / 2 + 267, height / 2 - 153, width, height), 134, COLOR_ACCENT);
    desktop_widgets(shell, ps);
    theme_round(ps, box((width - DOCK_SIZE * 91) / 2 - 8, 13, DOCK_SIZE * 91 + 10, 58), 22, COLOR_SURFACE);
    for (i = 0; i < DOCK_SIZE; ++i) {
        RECTL rect = dock_item(shell, i);
        theme_round(ps, rect, 12, COLOR_TILE);
        theme_icon(ps, icons[i], rect.xLeft + 8, rect.yBottom + 13, COLOR_ACCENT);
        rect.xLeft += 29;
        theme_text(ps, rect, labels[i], COLOR_TEXT, DT_LEFT);
    }
    WinEndPaint(ps);
}

static void dock_activate(Shell *shell, int item)
{
    switch (item) {
    case DOCK_ACTIVITIES: overview_show(shell, VIEW_APPS); break;
    case DOCK_FILES: files_show(shell); break;
    case DOCK_TERMINAL:
        if (!apps_open_object("<WP_OS2WIN>"))
            notify(shell, "OS/2 Command Prompt could not be opened.");
        break;
    case DOCK_SETTINGS: settings_show(shell, FALSE); break;
    }
}

static MRESULT EXPENTRY desktop_proc(HWND window, ULONG message, MPARAM mp1, MPARAM mp2)
{
    Shell *shell = WinQueryWindowPtr(window, 0);
    int i;
    if (!shell)
        return WinDefWindowProc(window, message, mp1, mp2);
    if (message == WM_PAINT) {
        draw_desktop(shell);
        return 0;
    }
    if (message == WM_BUTTON1CLICK) {
        LONG x = SHORT1FROMMP(mp1), y = SHORT2FROMMP(mp1);
        for (i = 0; i < WORKSPACE_COUNT; ++i)
            if (hit(workspace_item(i), x, y)) {
                workspace_select(shell, i);
                return 0;
            }
        for (i = 0; i < DOCK_SIZE; ++i)
            if (hit(dock_item(shell, i), x, y)) {
                dock_activate(shell, i);
                return 0;
            }
    }
    if (message == WM_CLOSE) {
        WinShowWindow(shell->desktop_frame, FALSE);
        return 0;
    }
    return WinDefWindowProc(window, message, mp1, mp2);
}

void desktop_position(Shell *shell)
{
    if (!shell->desktop_frame)
        return;
    if (!shell->modern_desktop) {
        WinShowWindow(shell->desktop_frame, FALSE);
        return;
    }
    WinSetWindowPos(shell->desktop_frame, HWND_BOTTOM, 0, 24, shell->width,
                    shell->height - 24 - PANEL_HEIGHT, SWP_MOVE | SWP_SIZE | SWP_ZORDER | SWP_SHOW);
}

BOOL desktop_create(Shell *shell)
{
    ULONG flags = FCF_NOBYTEALIGN;
    if (!WinRegisterClass(shell->anchor, DESKTOP_CLASS, desktop_proc, 0, sizeof(PVOID)))
        return FALSE;
    shell->desktop_frame = WinCreateStdWindow(HWND_DESKTOP, 0, &flags, DESKTOP_CLASS, "InvarWarp Desktop",
                                              0, NULLHANDLE, 0, &shell->desktop);
    if (!shell->desktop_frame || !shell->desktop)
        return FALSE;
    WinSetWindowPtr(shell->desktop, 0, shell);
    theme_font(shell->desktop);
    return TRUE;
}
