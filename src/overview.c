#include "theme.h"
#include "text.h"

#define ROW_HEIGHT 46
#define ROW_GAP 5
#define ROW_PITCH (ROW_HEIGHT + ROW_GAP)
#define MAX_ROWS 6

typedef struct {
    LONG width, height;
    int rows;
    RECTL apps, windows, close, search;
} Layout;

static Layout overview_layout(const Shell *shell)
{
    Layout layout;
    layout.width = shell->width - 24;
    if (layout.width > 532)
        layout.width = 532;
    layout.rows = (shell->height - PANEL_HEIGHT - 157) / ROW_PITCH;
    if (layout.rows > MAX_ROWS)
        layout.rows = MAX_ROWS;
    if (layout.rows < 1)
        layout.rows = 1;
    layout.height = 135 + layout.rows * ROW_PITCH;
    layout.apps = box(16, layout.height - 68, 101, 27);
    layout.windows = box(120, layout.height - 68, 86, 27);
    layout.close = box(layout.width - 42, layout.height - 39, 26, 25);
    layout.search = box(16, layout.height - 104, layout.width - 32, 28);
    return layout;
}

static RECTL row_box(const Layout *layout, int row)
{
    return box(16, layout->height - 113 - ROW_HEIGHT - row * ROW_PITCH,
               layout->width - 32, ROW_HEIGHT);
}

static RECTL row_action(RECTL row)
{
    return box(row.xRight - 89, row.yBottom + 10, 78, 26);
}

static int results(const Shell *shell, int *indices)
{
    int i, count = 0;
    if (shell->view == VIEW_APPS) {
        for (i = 0; i < shell->app_count; ++i)
            if (text_contains_folded(shell->apps[i].title, shell->search) ||
                text_contains_folded(shell->apps[i].detail, shell->search))
                indices[count++] = i;
    } else {
        for (i = 0; i < shell->task_count; ++i)
            if (text_contains_folded(shell->tasks[i].title, shell->search))
                indices[count++] = i;
    }
    return count;
}

static void select_result(Shell *shell, int item, int count, int rows)
{
    if (item >= count)
        item = count - 1;
    shell->selection = item < 0 ? 0 : item;
    if (shell->first > shell->selection)
        shell->first = shell->selection;
    if (shell->first < shell->selection - rows + 1)
        shell->first = shell->selection - rows + 1;
    if (shell->first > count - rows)
        shell->first = count > rows ? count - rows : 0;
}

static void refresh_tasks(Shell *shell)
{
    Task previous[MAX_TASKS];
    HSWITCH selected = NULLHANDLE;
    Layout layout = overview_layout(shell);
    int indices[MAX_TASKS], count, index, old_count = shell->task_count;
    int item = shell->selection;

    count = results(shell, indices);
    if (item < count)
        selected = shell->tasks[indices[item]].entry;
    bytes_copy(previous, shell->tasks, old_count * sizeof(previous[0]));
    tasks_refresh(shell);
    count = results(shell, indices);
    for (index = 0; selected && index < count; ++index)
        if (shell->tasks[indices[index]].entry == selected) {
            item = index;
            break;
        }
    select_result(shell, item, count, layout.rows);
    if (old_count != shell->task_count || !bytes_equal(previous, shell->tasks, old_count * sizeof(previous[0])))
        WinInvalidateRect(shell->overview, NULL, FALSE);
}

static void tab(HPS ps, RECTL rect, const char *label, BOOL selected)
{
    if (selected)
        theme_round(ps, rect, 10, COLOR_ACCENT);
    theme_text(ps, rect, label, selected ? COLOR_INK : COLOR_TEXT, DT_CENTER);
}

static void draw_result(HPS ps, const Shell *shell, RECTL row, int item, BOOL selected)
{
    const char *title, *detail;
    RECTL action = row_action(row);
    LONG label_width = row.xRight - row.xLeft - 69;
    LONG x = row.xLeft, y = row.yBottom;
    Icon icon;
    BOOL can_minimize = FALSE, minimized = FALSE;

    if (shell->view == VIEW_APPS) {
        const App *app = &shell->apps[item];
        title = app->title;
        detail = app->detail;
        icon = app->icon;
    } else {
        const Task *task = &shell->tasks[item];
        title = task->title;
        can_minimize = task->can_minimize;
        minimized = task->minimized;
        detail = minimized ? "Minimized" : "Switch to session";
        icon = ICON_TASKS;
        if (can_minimize)
            label_width -= 78;
    }

    if (selected) {
        theme_round(ps, row, 11, COLOR_EDGE);
        theme_round(ps, box(x + 1, y + 1, row.xRight - x - 2, ROW_HEIGHT - 2), 10, COLOR_HOVER);
        theme_round(ps, box(x + 5, y + 11, 2, 24), 2, COLOR_ACCENT);
    } else {
        theme_round(ps, row, 10, COLOR_TILE);
    }
    theme_round(ps, box(x + 13, y + 8, 30, 30), 9, COLOR_SURFACE);
    theme_icon(ps, icon, x + 20, y + 15, COLOR_ACCENT);
    theme_text(ps, box(x + 53, y + 22, label_width, 19), title, COLOR_TEXT, DT_LEFT);
    theme_text(ps, box(x + 53, y + 5, label_width, 17), detail, COLOR_MUTED, DT_LEFT);
    if (can_minimize) {
        theme_round(ps, action, 8, COLOR_SURFACE);
        theme_text(ps, action, minimized ? "Restore" : "Minimize", COLOR_TEXT, DT_CENTER);
    } else {
        theme_text(ps, box(row.xRight - 23, y + 8, 15, 30), ">", COLOR_MUTED, DT_CENTER);
    }
}

static void overview_paint(Shell *shell)
{
    Layout layout = overview_layout(shell);
    int indices[MAX_TASKS];
    int count = results(shell, indices), row, item;
    HPS ps = WinBeginPaint(shell->overview, NULLHANDLE, NULL);
    char status[32], *end;
    const char *hint = "Up / Down to select     Enter to open     Esc to close";
    if (shell->notice[0])
        hint = shell->notice;
    else if (shell->view == VIEW_TASKS)
        hint = "Enter to switch     F3 to minimize / restore     Esc to close";

    theme_begin(ps);
    theme_fill(ps, box(0, 0, layout.width, layout.height), COLOR_EDGE);
    theme_fill(ps, box(1, 1, layout.width - 2, layout.height - 2), COLOR_SURFACE);
    theme_text(ps, box(16, layout.height - 36, 200, 24), "InvarWarp", COLOR_TEXT, DT_LEFT);
    theme_round(ps, layout.close, 8, COLOR_TILE);
    theme_text(ps, layout.close, "x", COLOR_TEXT, DT_CENTER);
    tab(ps, layout.apps, "Applications", shell->view == VIEW_APPS);
    tab(ps, layout.windows, "Windows", shell->view == VIEW_TASKS);
    theme_round(ps, layout.search, 9, shell->search_focus ? COLOR_ACCENT : COLOR_EDGE);
    theme_round(ps, box(17, layout.search.yBottom + 1, layout.width - 34, 26), 8, COLOR_PANEL);
    theme_text(ps, box(26, layout.search.yBottom, layout.width - 52, 28),
               shell->search[0] ? shell->search : (shell->view == VIEW_APPS ? "Search applications" : "Search windows"),
               shell->search[0] ? COLOR_TEXT : COLOR_MUTED, DT_LEFT);

    for (row = 0; row < layout.rows && shell->first + row < count; ++row) {
        item = shell->first + row;
        draw_result(ps, shell, row_box(&layout, row), indices[item], item == shell->selection);
    }
    if (!count)
        theme_text(ps, row_box(&layout, 0), shell->search[0] ? "No matches" : "No open windows", COLOR_MUTED, DT_CENTER);

    if (count > layout.rows) {
        end = text_decimal(status, shell->first + 1, 1);
        *end++ = '-';
        end = text_decimal(end, shell->first + row, 1);
        end = text_copy(end, " of ", sizeof(status) - (end - status));
        text_decimal(end, count, 1);
    } else {
        end = text_decimal(status, count, 1);
        text_copy(end, count == 1 ? " result" : " results", sizeof(status) - (end - status));
    }
    theme_text(ps, box(16, 3, layout.width - 120, 23), hint,
               shell->notice[0] ? COLOR_ACCENT : COLOR_MUTED, DT_LEFT);
    theme_text(ps, box(layout.width - 112, 3, 96, 23), status, COLOR_MUTED, DT_RIGHT);
    WinEndPaint(ps);
}

static void reveal(Shell *shell)
{
    overview_position(shell, SWP_SHOW | SWP_ZORDER | SWP_ACTIVATE);
    WinSetFocus(HWND_DESKTOP, shell->overview);
    WinStartTimer(shell->anchor, shell->overview, OVERVIEW_TIMER, 500);
    WinInvalidateRect(shell->overview, NULL, FALSE);
    WinInvalidateRect(shell->panel, NULL, FALSE);
}

static void choose(Shell *shell, int index, BOOL minimize)
{
    BOOL success;
    if (!minimize)
        overview_hide(shell);
    if (shell->view == VIEW_APPS) {
        success = apps_launch(&shell->apps[index]);
    } else if (minimize) {
        const Task *task = &shell->tasks[index];
        if (!task->can_minimize)
            return;
        success = tasks_toggle_minimized(shell->anchor, task);
        if (success) {
            refresh_tasks(shell);
            return;
        }
    } else {
        success = tasks_activate(&shell->tasks[index]);
    }
    if (!success) {
        text_copy(shell->notice, shell->view == VIEW_APPS ?
                  "Application could not be opened." : "Window action could not be completed.", sizeof(shell->notice));
        if (minimize)
            WinInvalidateRect(shell->overview, NULL, FALSE);
        else
            reveal(shell);
    }
}

static BOOL overview_key(Shell *shell, MPARAM mp1, MPARAM mp2)
{
    USHORT flags = SHORT1FROMMP(mp1), key = SHORT2FROMMP(mp2);
    USHORT character = SHORT1FROMMP(mp2);
    Layout layout = overview_layout(shell);
    int indices[MAX_TASKS], count = results(shell, indices), next = shell->selection;
    size_t length = text_length(shell->search);

    if (flags & KC_KEYUP)
        return FALSE;
    if (flags & KC_VIRTUALKEY) {
        switch (key) {
        case VK_ESC: overview_hide(shell); return TRUE;
        case VK_F1: overview_show(shell, VIEW_APPS); return TRUE;
        case VK_F2: overview_show(shell, VIEW_TASKS); return TRUE;
        case VK_TAB:
        case VK_BACKTAB:
            shell->search_focus = !shell->search_focus;
            break;
        case VK_UP: --next; shell->search_focus = FALSE; break;
        case VK_DOWN: ++next; shell->search_focus = FALSE; break;
        case VK_PAGEUP: next -= layout.rows; shell->search_focus = FALSE; break;
        case VK_PAGEDOWN: next += layout.rows; shell->search_focus = FALSE; break;
        case VK_HOME: next = 0; shell->search_focus = FALSE; break;
        case VK_END: next = count - 1; shell->search_focus = FALSE; break;
        case VK_ENTER:
        case VK_NEWLINE:
        case VK_F3:
            if (count && (key != VK_F3 || shell->view == VIEW_TASKS))
                choose(shell, indices[shell->selection], key == VK_F3);
            return TRUE;
        case VK_BACKSPACE:
            if (length)
                shell->search[length - 1] = '\0';
            next = 0;
            shell->search_focus = TRUE;
            break;
        default:
            if (key != VK_SPACE)
                return FALSE;
        }
    }
    if ((flags & (KC_CHAR | KC_ALT | KC_CTRL)) == KC_CHAR && character >= ' ' && character <= '~' &&
        length + 1 < sizeof(shell->search)) {
        shell->search[length] = (char)character;
        shell->search[length + 1] = '\0';
        next = 0;
        shell->search_focus = TRUE;
    }
    shell->notice[0] = '\0';
    select_result(shell, next, results(shell, indices), layout.rows);
    WinInvalidateRect(shell->overview, NULL, FALSE);
    return TRUE;
}

static void overview_click(Shell *shell, LONG x, LONG y)
{
    Layout layout = overview_layout(shell);
    int indices[MAX_TASKS], count, row, item;
    if (hit(layout.close, x, y)) {
        overview_hide(shell);
    } else if (hit(layout.apps, x, y)) {
        overview_show(shell, VIEW_APPS);
    } else if (hit(layout.windows, x, y)) {
        overview_show(shell, VIEW_TASKS);
    } else if (hit(layout.search, x, y)) {
        shell->search_focus = TRUE;
        WinInvalidateRect(shell->overview, NULL, FALSE);
    } else {
        count = results(shell, indices);
        for (row = 0; row < layout.rows && shell->first + row < count; ++row) {
            RECTL rect = row_box(&layout, row);
            if (!hit(rect, x, y))
                continue;
            item = shell->first + row;
            shell->selection = item;
            shell->search_focus = FALSE;
            choose(shell, indices[item], shell->view == VIEW_TASKS && shell->tasks[indices[item]].can_minimize &&
                                        hit(row_action(rect), x, y));
            WinInvalidateRect(shell->overview, NULL, FALSE);
            break;
        }
    }
}

void overview_position(Shell *shell, ULONG flags)
{
    Layout layout = overview_layout(shell);
    int indices[MAX_TASKS];
    select_result(shell, shell->selection, results(shell, indices), layout.rows);
    WinSetWindowPos(shell->overview_frame, HWND_TOP, (shell->width - layout.width) / 2,
                    shell->height - PANEL_HEIGHT - layout.height - 8,
                    layout.width, layout.height, SWP_MOVE | SWP_SIZE | flags);
}

void overview_show(Shell *shell, View view)
{
    shell->view = view;
    shell->first = shell->selection = 0;
    shell->search[0] = shell->notice[0] = '\0';
    shell->search_focus = TRUE;
    if (view == VIEW_TASKS)
        tasks_refresh(shell);
    reveal(shell);
}

void overview_hide(Shell *shell)
{
    WinStopTimer(shell->anchor, shell->overview, OVERVIEW_TIMER);
    WinShowWindow(shell->overview_frame, FALSE);
    WinInvalidateRect(shell->panel, NULL, FALSE);
}

static MRESULT EXPENTRY overview_proc(HWND window, ULONG message, MPARAM mp1, MPARAM mp2)
{
    Shell *shell = WinQueryWindowPtr(window, 0);
    HWND active;
    if (!shell)
        return WinDefWindowProc(window, message, mp1, mp2);
    switch (message) {
    case WM_PAINT:
        overview_paint(shell);
        return 0;
    case WM_BUTTON1CLICK:
        overview_click(shell, SHORT1FROMMP(mp1), SHORT2FROMMP(mp1));
        return 0;
    case WM_CHAR:
        if (overview_key(shell, mp1, mp2))
            return (MRESULT)TRUE;
        break;
    case WM_TIMER:
        if (SHORT1FROMMP(mp1) != OVERVIEW_TIMER)
            break;
        active = WinQueryActiveWindow(HWND_DESKTOP);
        if (active != shell->overview_frame && active != shell->panel_frame && WinQueryFocus(HWND_DESKTOP) != window)
            overview_hide(shell);
        else if (shell->view == VIEW_TASKS)
            refresh_tasks(shell);
        return 0;
    case WM_CLOSE:
        overview_hide(shell);
        return 0;
    }
    return WinDefWindowProc(window, message, mp1, mp2);
}

BOOL overview_create(Shell *shell)
{
    ULONG flags = FCF_NOBYTEALIGN;
    if (!WinRegisterClass(shell->anchor, "InvarWarpOverview", overview_proc, 0, sizeof(PVOID)))
        return FALSE;
    shell->overview_frame = WinCreateStdWindow(HWND_DESKTOP, 0, &flags, "InvarWarpOverview", "InvarWarp Overview",
                                              0, NULLHANDLE, 0, &shell->overview);
    if (!shell->overview_frame || !shell->overview)
        return FALSE;
    WinSetWindowPtr(shell->overview, 0, shell);
    theme_font(shell->overview);
    return TRUE;
}
