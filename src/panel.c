#include "theme.h"
#include "text.h"

enum { BUTTON_APPS, BUTTON_TASKS, BUTTON_FILES, BUTTON_QUICK, BUTTON_DESKTOP, BUTTON_COUNT, EXIT_COMMAND = 100 };

static RECTL button(Shell *shell, int index)
{
    switch (index) {
    case BUTTON_APPS: return box(12, 5, 93, 26);
    case BUTTON_TASKS: return box(110, 5, 83, 26);
    case BUTTON_FILES: return box(198, 5, 65, 26);
    case BUTTON_QUICK: return box(shell->width - 182, 5, 81, 26);
    default: return box(shell->width - 94, 5, 82, 26);
    }
}

static void panel_draw(Shell *shell)
{
    static const char *const weekdays[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    static const char *const months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    static const char *const labels[] = {"Activities", "Windows", "Files", "Quick", "Desktop"};
    static const Icon icons[] = {ICON_APPS, ICON_TASKS, ICON_FOLDER, ICON_BELL, ICON_DESKTOP};
    BOOL overview_open = WinIsWindowVisible(shell->overview_frame);
    BOOL active = WinQueryActiveWindow(HWND_DESKTOP) == shell->panel_frame;
    DATETIME now;
    HPS ps = WinBeginPaint(shell->panel, NULLHANDLE, NULL);
    char clock[40] = "";
    char *end;
    int i;

    theme_begin(ps);
    theme_fill(ps, box(0, 0, shell->width, PANEL_HEIGHT), COLOR_PANEL);
    theme_fill(ps, box(0, 0, shell->width, 1), COLOR_EDGE);
    if (DosGetDateTime(&now) == 0 && now.weekday < 7 && now.month >= 1 && now.month <= 12) {
        end = text_copy(clock, weekdays[now.weekday], sizeof(clock));
        *end++ = ' ';
        end = text_decimal(end, now.day, 1);
        *end++ = ' ';
        end = text_copy(end, months[now.month - 1], sizeof(clock) - (end - clock));
        *end++ = ' ';
        *end++ = ' ';
        *end++ = ' ';
        end = text_decimal(end, now.hours, 2);
        *end++ = ':';
        text_decimal(end, now.minutes, 2);
        shell->clock_minute = (unsigned long)now.hours * 60 + now.minutes;
    }
    theme_text(ps, box(shell->width / 2 - 56, 1, 112, PANEL_HEIGHT - 1), clock, COLOR_TEXT, DT_CENTER);

    for (i = 0; i < BUTTON_COUNT; ++i) {
        RECTL rect = button(shell, i);
        BOOL selected = overview_open && ((i == BUTTON_APPS && shell->view == VIEW_APPS) ||
                                          (i == BUTTON_TASKS && shell->view == VIEW_TASKS));
        if (i == BUTTON_DESKTOP && (shell->desktop_task_count || shell->desktop_files || shell->desktop_settings))
            selected = TRUE;
        if (selected || (active && shell->panel_focus == i))
            theme_round(ps, rect, 9, COLOR_HOVER);
        theme_icon(ps, icons[i], rect.xLeft + 7, 10, selected ? COLOR_ACCENT : COLOR_MUTED);
        rect.xLeft += 29;
        theme_text(ps, rect, i == BUTTON_DESKTOP && selected ? "Restore" : labels[i],
                   selected ? COLOR_ACCENT : COLOR_TEXT, DT_LEFT);
        if (i == BUTTON_QUICK && !shell->quiet && notify_unread(shell))
            theme_round(ps, box(rect.xRight - 16, 15, 7, 7), 5, COLOR_ACCENT);
    }
    WinEndPaint(ps);
}

void panel_position(Shell *shell, ULONG flags)
{
    WinSetWindowPos(shell->panel_frame, HWND_TOP, 0, shell->height - PANEL_HEIGHT,
                    shell->width, PANEL_HEIGHT, SWP_MOVE | SWP_SIZE | flags);
}

static void panel_tick(Shell *shell)
{
    LONG width = WinQuerySysValue(HWND_DESKTOP, SV_CXSCREEN);
    LONG height = WinQuerySysValue(HWND_DESKTOP, SV_CYSCREEN);
    HWND active = WinQueryActiveWindow(HWND_DESKTOP);
    SWP position;
    DATETIME now;

    if (width != shell->width || height != shell->height) {
        shell->width = width;
        shell->height = height;
        panel_position(shell, 0);
        overview_position(shell, 0);
        desktop_position(shell);
        WinInvalidateRect(shell->overview, NULL, FALSE);
        WinInvalidateRect(shell->panel, NULL, FALSE);
    }
    /* Leave room for any active application's title bar that reaches the panel. */
    if (WinQueryWindow(HWND_DESKTOP, QW_TOP) != shell->panel_frame &&
        (active == shell->overview_frame || !active || !WinQueryWindowPos(active, &position) ||
         position.y + position.cy <= shell->height - PANEL_HEIGHT || active == shell->panel_frame))
        WinSetWindowPos(shell->panel_frame, HWND_TOP, 0, 0, 0, 0, SWP_ZORDER);

    if (DosGetDateTime(&now) == 0 && shell->clock_minute != (unsigned long)now.hours * 60 + now.minutes) {
        WinInvalidateRect(shell->panel, NULL, FALSE);
        if (shell->desktop)
            WinInvalidateRect(shell->desktop, NULL, FALSE);
    }
    workspace_follow_focus(shell);
}

static void panel_action(Shell *shell, int item)
{
    shell->panel_focus = item;
    if (item == BUTTON_DESKTOP) {
        overview_hide(shell);
        tasks_toggle_desktop(shell);
        WinInvalidateRect(shell->panel, NULL, FALSE);
    } else if (item == BUTTON_FILES) {
        overview_hide(shell);
        files_show(shell);
    } else if (item == BUTTON_QUICK) {
        overview_hide(shell);
        settings_show(shell, TRUE);
    } else if (WinIsWindowVisible(shell->overview_frame) && shell->view == (View)item) {
        overview_hide(shell);
    } else {
        overview_show(shell, (View)item);
    }
}

static void panel_menu(HWND window, MPARAM point)
{
    HWND menu = WinCreateMenu(window, NULL);
    MENUITEM item;
    POINTL location;
    if (!menu)
        return;
    bytes_zero(&item, sizeof(item));
    item.iPosition = MIT_END;
    item.afStyle = MIS_TEXT;
    item.id = EXIT_COMMAND;
    WinSendMsg(menu, MM_INSERTITEM, MPFROMP(&item), MPFROMP("Exit InvarWarp"));
    location.x = SHORT1FROMMP(point);
    location.y = SHORT2FROMMP(point);
    WinMapWindowPoints(window, HWND_DESKTOP, &location, 1);
    if (!WinPopupMenu(HWND_DESKTOP, window, menu, location.x, location.y, 0,
                      PU_HCONSTRAIN | PU_VCONSTRAIN | PU_MOUSEBUTTON1 | PU_MOUSEBUTTON2 | PU_KEYBOARD))
        WinDestroyWindow(menu);
}

static MRESULT EXPENTRY panel_proc(HWND window, ULONG message, MPARAM mp1, MPARAM mp2)
{
    Shell *shell = WinQueryWindowPtr(window, 0);
    int i;
    USHORT key;
    if (!shell)
        return WinDefWindowProc(window, message, mp1, mp2);
    switch (message) {
    case WM_PAINT:
        panel_draw(shell);
        return 0;
    case WM_TIMER:
        if (SHORT1FROMMP(mp1) == PANEL_TIMER)
            panel_tick(shell);
        return 0;
    case WM_BUTTON1CLICK:
        for (i = 0; i < BUTTON_COUNT; ++i)
            if (hit(button(shell, i), SHORT1FROMMP(mp1), SHORT2FROMMP(mp1))) {
                panel_action(shell, i);
                break;
            }
        return 0;
    case WM_CONTEXTMENU:
        panel_menu(window, mp1);
        return 0;
    case WM_MENUEND:
        if (HWNDFROMMP(mp2))
            WinDestroyWindow(HWNDFROMMP(mp2));
        return 0;
    case WM_COMMAND:
        if (SHORT1FROMMP(mp1) == EXIT_COMMAND)
            WinPostMsg(window, WM_CLOSE, 0, 0);
        return 0;
    case WM_CHAR:
        if ((SHORT1FROMMP(mp1) & (KC_VIRTUALKEY | KC_KEYUP)) != KC_VIRTUALKEY)
            break;
        key = SHORT2FROMMP(mp2);
        if (key == VK_TAB || key == VK_RIGHT || key == VK_LEFT || key == VK_BACKTAB) {
            i = key == VK_LEFT || key == VK_BACKTAB ? BUTTON_COUNT - 1 : 1;
            shell->panel_focus = (shell->panel_focus + i) % BUTTON_COUNT;
            WinInvalidateRect(window, NULL, FALSE);
        } else if (key == VK_ENTER || key == VK_NEWLINE || key == VK_SPACE) {
            panel_action(shell, shell->panel_focus);
        } else if (key == VK_F4 && (SHORT1FROMMP(mp1) & KC_ALT)) {
            WinPostMsg(window, WM_CLOSE, 0, 0);
        } else {
            break;
        }
        return (MRESULT)TRUE;
    case WM_ACTIVATE:
    case IW_REFRESH:
        WinInvalidateRect(window, NULL, FALSE);
        break;
    case WM_CLOSE:
        WinPostMsg(window, WM_QUIT, 0, 0);
        return 0;
    case WM_DESTROY:
        WinStopTimer(shell->anchor, window, PANEL_TIMER);
        return 0;
    }
    return WinDefWindowProc(window, message, mp1, mp2);
}

BOOL panel_create(Shell *shell)
{
    ULONG flags = FCF_NOBYTEALIGN | FCF_TASKLIST;
    shell->width = WinQuerySysValue(HWND_DESKTOP, SV_CXSCREEN);
    shell->height = WinQuerySysValue(HWND_DESKTOP, SV_CYSCREEN);
    if (!WinRegisterClass(shell->anchor, PANEL_CLASS, panel_proc, 0, sizeof(PVOID)))
        return FALSE;
    shell->panel_frame = WinCreateStdWindow(HWND_DESKTOP, 0, &flags, PANEL_CLASS, "InvarWarp",
                                           0, NULLHANDLE, 0, &shell->panel);
    if (!shell->panel_frame || !shell->panel)
        return FALSE;
    WinSetWindowPtr(shell->panel, 0, shell);
    theme_font(shell->panel);
    return WinStartTimer(shell->anchor, shell->panel, PANEL_TIMER, 1000) != 0;
}
