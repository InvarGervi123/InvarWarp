#include "theme.h"
#include "text.h"

#define SETTINGS_CLASS "InvarWarpSettings"

enum { SET_THEME, SET_QUIET, SET_DESKTOP, SET_STARTUP, SET_SYSTEM, SET_DRIVES, SET_COUNT };

static const char *const titles[] = {"Appearance", "Do not disturb", "Desktop surface",
                                     "Start with OS/2", "OS/2 System Setup", "Workplace Shell Drives"};
static const char *const descriptions[] = {
    "Use one palette across the shell and its tools",
    "Mute the panel's unread indicator",
    "Show the InvarWarp wallpaper, dock and widgets",
    "Use the Workplace Shell Startup folder",
    "Open IBM's operating system settings",
    "Open IBM's drive and volume objects"
};
static int quick_first;

static const char *value(Shell *shell, int item)
{
    switch (item) {
    case SET_THEME: return shell->light ? "Light" : "Dark";
    case SET_QUIET: return shell->quiet ? "On" : "Off";
    case SET_DESKTOP: return shell->modern_desktop ? "InvarWarp" : "Classic";
    case SET_STARTUP: return startup_enabled() ? "On" : "Off";
    default: return "Open";
    }
}

static RECTL setting_row(LONG width, LONG height, int item)
{
    return box(16, height - 94 - item * 48, width - 32, 42);
}

static RECTL quick_button(LONG width, LONG height, int item)
{
    return box(16 + item * ((width - 24) / 3), height - 100, (width - 40) / 3, 46);
}

static RECTL mode_button(LONG width, LONG height)
{
    return box(width - 118, height - 39, 102, 25);
}

static RECTL clear_button(LONG width, LONG height)
{
    return box(width - 82, height - 130, 66, 22);
}

static void mark_read(Shell *shell)
{
    int i;
    for (i = 0; i < shell->notification_count; ++i)
        shell->notifications[i].unread = FALSE;
    WinInvalidateRect(shell->panel, NULL, FALSE);
}

static void show_mode(Shell *shell, BOOL quick)
{
    shell->quick_settings = quick;
    quick_first = 0;
    if (quick)
        mark_read(shell);
    WinSetWindowText(shell->settings_frame, quick ? "InvarWarp Quick Settings" : "InvarWarp Settings");
    WinInvalidateRect(shell->settings, NULL, FALSE);
}

static void setting_apply(Shell *shell, int item)
{
    BOOL previous, written;
    switch (item) {
    case SET_THEME:
        shell->light = !shell->light;
        theme_select(shell->light);
        if (preferences_write(shell, "Light", shell->light))
            notify(shell, shell->light ? "Light appearance enabled." : "Dark appearance enabled.");
        else
            notify(shell, "Appearance changed for this session only.");
        shell_refresh(shell);
        break;
    case SET_QUIET:
        shell->quiet = !shell->quiet;
        if (!preferences_write(shell, "Quiet", shell->quiet))
            notify(shell, "Do not disturb changed for this session only.");
        WinInvalidateRect(shell->panel, NULL, FALSE);
        break;
    case SET_DESKTOP:
        shell->modern_desktop = !shell->modern_desktop;
        if (!preferences_write(shell, "Desktop", shell->modern_desktop))
            notify(shell, "Desktop preference changed for this session only.");
        desktop_position(shell);
        break;
    case SET_STARTUP:
        previous = startup_enabled();
        written = startup_set(shell, !previous);
        notify(shell, !written ? "Workplace Shell could not update automatic startup." :
               previous ? "Automatic startup disabled." : "Automatic startup enabled.");
        break;
    case SET_SYSTEM:
        if (!apps_open_object("<WP_CONFIG>"))
            notify(shell, "OS/2 System Setup could not be opened.");
        break;
    case SET_DRIVES:
        if (!apps_open_object("<WP_DRIVES>"))
            notify(shell, "Workplace Shell Drives could not be opened.");
        break;
    }
    WinInvalidateRect(shell->settings, NULL, FALSE);
}

static void draw_quick(HPS ps, Shell *shell, LONG width, LONG height)
{
    int i;
    for (i = 0; i < 3; ++i) {
        RECTL rect = quick_button(width, height, i);
        theme_round(ps, rect, 10, COLOR_TILE);
        theme_text(ps, box(rect.xLeft + 8, rect.yTop - 23, rect.xRight - rect.xLeft - 16, 19),
                   titles[i], COLOR_TEXT, DT_LEFT);
        theme_text(ps, box(rect.xLeft + 8, rect.yBottom + 3, rect.xRight - rect.xLeft - 16, 20),
                   value(shell, i), COLOR_ACCENT, DT_LEFT);
    }
    theme_text(ps, box(16, height - 130, width - 115, 22), "Notifications", COLOR_TEXT, DT_LEFT);
    theme_chip(ps, clear_button(width, height), "Clear", FALSE);
    for (i = 0; quick_first + i < shell->notification_count && height - 163 - i * 28 > 23; ++i) {
        const Notification *item = &shell->notifications[quick_first + i];
        LONG y = height - 163 - i * 28;
        theme_round(ps, box(16, y, width - 32, 24), 7, COLOR_SURFACE);
        theme_text(ps, box(23, y, 41, 24), item->time, COLOR_MUTED, DT_LEFT);
        theme_text(ps, box(68, y, width - 94, 24), item->text, COLOR_TEXT, DT_LEFT);
    }
    if (!shell->notification_count)
        theme_text(ps, box(16, height - 173, width - 32, 30), "No notifications", COLOR_MUTED, DT_LEFT);
    else
        theme_text(ps, box(16, 2, width - 32, 20), "Up / Down to browse history", COLOR_MUTED, DT_LEFT);
}

static void settings_paint(Shell *shell)
{
    HPS ps = WinBeginPaint(shell->settings, NULLHANDLE, NULL);
    RECTL bounds;
    LONG width, height;
    int i;
    WinQueryWindowRect(shell->settings, &bounds);
    width = bounds.xRight;
    height = bounds.yTop;
    theme_begin(ps);
    theme_fill(ps, bounds, COLOR_PANEL);
    theme_text(ps, box(16, height - 39, width - 155, 25),
               shell->quick_settings ? "Quick Settings" : "System Settings", COLOR_TEXT, DT_LEFT);
    theme_chip(ps, mode_button(width, height), shell->quick_settings ? "All settings" : "Quick settings", TRUE);
    if (shell->quick_settings) {
        draw_quick(ps, shell, width, height);
    } else {
        for (i = 0; i < SET_COUNT; ++i) {
            RECTL rect = setting_row(width, height, i);
            theme_round(ps, rect, 10, COLOR_TILE);
            theme_text(ps, box(rect.xLeft + 11, rect.yBottom + 21, width - 138, 18),
                       titles[i], COLOR_TEXT, DT_LEFT);
            theme_text(ps, box(rect.xLeft + 11, rect.yBottom + 3, width - 138, 18),
                       descriptions[i], COLOR_MUTED, DT_LEFT);
            theme_chip(ps, box(rect.xRight - 82, rect.yBottom + 9, 72, 24), value(shell, i), FALSE);
        }
    }
    WinEndPaint(ps);
}

static MRESULT EXPENTRY settings_proc(HWND window, ULONG message, MPARAM mp1, MPARAM mp2)
{
    Shell *shell = WinQueryWindowPtr(window, 0);
    RECTL rect;
    int i;
    if (!shell)
        return WinDefWindowProc(window, message, mp1, mp2);
    switch (message) {
    case WM_PAINT: settings_paint(shell); return 0;
    case WM_BUTTON1CLICK:
        {
            LONG x = SHORT1FROMMP(mp1), y = SHORT2FROMMP(mp1);
            WinQueryWindowRect(window, &rect);
            if (hit(mode_button(rect.xRight, rect.yTop), x, y)) {
                settings_show(shell, !shell->quick_settings);
                return 0;
            }
            if (shell->quick_settings && hit(clear_button(rect.xRight, rect.yTop), x, y)) {
                shell->notification_count = 0;
                quick_first = 0;
                mark_read(shell);
                WinInvalidateRect(window, NULL, FALSE);
                return 0;
            }
            for (i = 0; i < (shell->quick_settings ? 3 : SET_COUNT); ++i) {
                RECTL target = shell->quick_settings ? quick_button(rect.xRight, rect.yTop, i) :
                                                       setting_row(rect.xRight, rect.yTop, i);
                if (hit(target, x, y)) {
                    setting_apply(shell, i);
                    break;
                }
            }
        }
        return 0;
    case WM_CHAR:
        {
            USHORT flags = SHORT1FROMMP(mp1), c = SHORT1FROMMP(mp2) | 0x20;
            if ((flags & (KC_CHAR | KC_KEYUP | KC_ALT | KC_CTRL)) == KC_CHAR) {
                if (c == 'a')
                    setting_apply(shell, SET_THEME);
                else if (c == 'd')
                    setting_apply(shell, SET_QUIET);
                else if (c == 'c')
                    setting_apply(shell, SET_DESKTOP);
                else if (c == 's' && !shell->quick_settings)
                    setting_apply(shell, SET_STARTUP);
                else if (c == 'q')
                    settings_show(shell, !shell->quick_settings);
                else
                    break;
                return (MRESULT)TRUE;
            }
        }
        if ((SHORT1FROMMP(mp1) & (KC_VIRTUALKEY | KC_KEYUP)) == KC_VIRTUALKEY) {
            USHORT key = SHORT2FROMMP(mp2);
            if (key >= VK_F1 && key <= VK_F6) {
                setting_apply(shell, key - VK_F1);
                return (MRESULT)TRUE;
            }
            if (key == VK_F7) {
                settings_show(shell, !shell->quick_settings);
                return (MRESULT)TRUE;
            }
            if (shell->quick_settings && (key == VK_UP || key == VK_DOWN || key == VK_DELETE)) {
                if (key == VK_UP && quick_first)
                    --quick_first;
                else if (key == VK_DOWN && quick_first + 1 < shell->notification_count)
                    ++quick_first;
                else if (key == VK_DELETE) {
                    shell->notification_count = quick_first = 0;
                    mark_read(shell);
                }
                WinInvalidateRect(window, NULL, FALSE);
                return (MRESULT)TRUE;
            }
            if (key == VK_ESC) {
                WinShowWindow(shell->settings_frame, FALSE);
                return (MRESULT)TRUE;
            }
        }
        break;
    case WM_CLOSE:
        WinShowWindow(shell->settings_frame, FALSE);
        return 0;
    }
    return WinDefWindowProc(window, message, mp1, mp2);
}

void settings_show(Shell *shell, BOOL quick)
{
    LONG width = shell->width < 684 ? shell->width - 72 : 612;
    LONG height = shell->height - 80;
    LONG x, y;
    if (height > 445)
        height = 445;
    if (quick && width > 420)
        width = 420;
    if (quick && height > 350)
        height = 350;
    x = quick ? shell->width - width - 16 : (shell->width - width) / 2;
    y = quick ? shell->height - PANEL_HEIGHT - height - 8 : 32;
    show_mode(shell, quick);
    WinSetWindowPos(shell->settings_frame, HWND_TOP, x, y, width, height,
                    SWP_MOVE | SWP_SIZE | SWP_ZORDER | SWP_SHOW | SWP_ACTIVATE);
    WinSetFocus(HWND_DESKTOP, shell->settings);
}

BOOL settings_create(Shell *shell)
{
    ULONG flags = FCF_TITLEBAR | FCF_SYSMENU | FCF_DLGBORDER;
    if (!WinRegisterClass(shell->anchor, SETTINGS_CLASS, settings_proc, 0, sizeof(PVOID)))
        return FALSE;
    shell->settings_frame = WinCreateStdWindow(HWND_DESKTOP, 0, &flags, SETTINGS_CLASS, "InvarWarp Settings",
                                             0, NULLHANDLE, 0, &shell->settings);
    if (!shell->settings_frame || !shell->settings)
        return FALSE;
    WinSetWindowPtr(shell->settings, 0, shell);
    theme_font(shell->settings);
    return TRUE;
}
