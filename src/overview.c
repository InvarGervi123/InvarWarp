#include "theme.h"
#include "text.h"

enum { ACTION_OPEN, ACTION_MINIMIZE, ACTION_LEFT, ACTION_RIGHT, ACTION_UNSNAP, ACTION_MOVE };

typedef struct {
    LONG width, height, top, tile_width, tile_height;
    int columns, page;
    RECTL apps, windows, close, search;
} Layout;

static Layout layout_for(const Shell *shell)
{
    Layout l;
    int rows;
    l.width = shell->width - 32;
    if (l.width > 760)
        l.width = 760;
    l.height = shell->height - PANEL_HEIGHT - 42;
    if (l.height > 540)
        l.height = 540;
    l.columns = shell->view == VIEW_APPS ? 3 : 2;
    l.tile_height = shell->view == VIEW_APPS ? 66 : 95;
    l.tile_width = (l.width - 32 - (l.columns - 1) * 8) / l.columns;
    l.top = l.height - (shell->view == VIEW_APPS ? 116 : 150);
    rows = (l.top - 24) / (l.tile_height + 8);
    l.page = (rows < 1 ? 1 : rows) * l.columns;
    l.apps = box(16, l.height - 67, 104, 26);
    l.windows = box(125, l.height - 67, 99, 26);
    l.close = box(l.width - 44, l.height - 36, 28, 25);
    l.search = box(16, l.height - 103, l.width - 32, 28);
    return l;
}

static RECTL tile(const Layout *l, int index)
{
    return box(16 + index % l->columns * (l->tile_width + 8),
               l->top - l->tile_height - index / l->columns * (l->tile_height + 8),
               l->tile_width, l->tile_height);
}

static RECTL space_button(const Layout *l, int index)
{
    return box(104 + index * 34, l->height - 139, 29, 24);
}

static RECTL action_button(RECTL rect, int action)
{
    static const int offsets[] = {0, 0, 67, 99, 131, 175};
    static const int widths[] = {0, 63, 28, 28, 40, 43};
    return box(rect.xLeft + 8 + offsets[action], rect.yBottom + 6, widths[action], 21);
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
        for (i = 0; i < shell->task_count; ++i) {
            const Task *task = &shell->tasks[i];
            if ((task->workspace < 0 || task->workspace == shell->workspace) &&
                text_contains_folded(task->title, shell->search))
                indices[count++] = i;
        }
    }
    return count;
}

static void select_result(Shell *shell, int item, int count, const Layout *l)
{
    int latest = count > 0 ? (count - 1) / l->columns * l->columns : 0;
    if (item >= count)
        item = count - 1;
    shell->selection = item < 0 ? 0 : item;
    if (shell->first > shell->selection || shell->first > latest)
        shell->first = shell->selection / l->columns * l->columns;
    if (shell->selection >= shell->first + l->page)
        shell->first = (shell->selection / l->columns + 1) * l->columns - l->page;
}

static void refresh_tasks(Shell *shell)
{
    Task previous[MAX_TASKS];
    HSWITCH selected = NULLHANDLE;
    HWND window = NULLHANDLE;
    Layout l = layout_for(shell);
    int indices[MAX_TASKS], count, index, old_count = shell->task_count;
    int item = shell->selection;
    count = results(shell, indices);
    if (item < count) {
        selected = shell->tasks[indices[item]].entry;
        window = shell->tasks[indices[item]].window;
    }
    bytes_copy(previous, shell->tasks, old_count * sizeof(previous[0]));
    tasks_refresh(shell);
    count = results(shell, indices);
    for (index = 0; selected && index < count; ++index)
        if (shell->tasks[indices[index]].entry == selected && shell->tasks[indices[index]].window == window) {
            item = index;
            break;
        }
    select_result(shell, item, count, &l);
    if (old_count != shell->task_count || !bytes_equal(previous, shell->tasks, old_count * sizeof(previous[0])))
        WinInvalidateRect(shell->overview, NULL, FALSE);
}

static void draw_app(HPS ps, RECTL rect, const App *app)
{
    LONG x = rect.xLeft, y = rect.yBottom, width = rect.xRight - x;
    theme_round(ps, box(x + 12, y + 26, 30, 30), 9, COLOR_SURFACE);
    theme_icon(ps, app->icon, x + 19, y + 33, COLOR_ACCENT);
    theme_text(ps, box(x + 50, y + 32, width - 58, 21), app->title, COLOR_TEXT, DT_LEFT);
    theme_text(ps, box(x + 12, y + 5, width - 24, 18), app->detail, COLOR_MUTED, DT_LEFT);
}

static void draw_task(const Shell *shell, HPS ps, RECTL rect, const Task *task)
{
    static const char *const actions[] = {"", "Minimize", "Left", "Right", "Undo", "Move"};
    LONG x = rect.xLeft, y = rect.yBottom, width = rect.xRight - x;
    int action, limit = task->workspace >= 0 ? ACTION_MOVE : ACTION_MINIMIZE;
    if (!preview_draw(shell, ps, task->window, box(x + 10, y + 32, 78, 51))) {
        theme_round(ps, box(x + 10, y + 32, 78, 51), 8, COLOR_PANEL);
        theme_fill(ps, box(x + 14, y + 68, 70, 10), COLOR_EDGE);
        theme_fill(ps, box(x + 19, y + 51, 35, 2), COLOR_MUTED);
        theme_fill(ps, box(x + 19, y + 45, 52, 2), COLOR_EDGE);
        theme_fill(ps, box(x + 19, y + 39, 45, 2), COLOR_EDGE);
    }
    theme_text(ps, box(x + 98, y + 58, width - 110, 25), task->title, COLOR_TEXT, DT_LEFT);
    theme_text(ps, box(x + 98, y + 35, width - 110, 23),
               task->minimized ? "Minimized" : task->workspace < 0 ? "Shared session" : "Open window",
               COLOR_MUTED, DT_LEFT);
    if (!task->can_minimize)
        return;
    for (action = ACTION_MINIMIZE; action <= limit; ++action)
        theme_chip(ps, action_button(rect, action),
                   action == ACTION_MINIMIZE && task->minimized ? "Restore" : actions[action], FALSE);
}

static void overview_paint(Shell *shell)
{
    Layout l = layout_for(shell);
    int indices[MAX_TASKS];
    int count = results(shell, indices), i;
    HPS ps = WinBeginPaint(shell->overview, NULLHANDLE, NULL);
    char status[32], number[2], *end;
    const char *hint = shell->notice[0] ? shell->notice :
        shell->view == VIEW_APPS ? "Arrow keys to select    Enter to launch" : "Enter to switch    F5/F6 snap    F8 move";

    theme_begin(ps);
    theme_fill(ps, box(0, 0, l.width, l.height), COLOR_EDGE);
    theme_fill(ps, box(1, 1, l.width - 2, l.height - 2), COLOR_PANEL);
    theme_text(ps, box(16, l.height - 36, 220, 25), "Activities", COLOR_TEXT, DT_LEFT);
    theme_chip(ps, l.close, "x", FALSE);
    theme_chip(ps, l.apps, "Applications", shell->view == VIEW_APPS);
    theme_chip(ps, l.windows, "Windows", shell->view == VIEW_TASKS);
    theme_round(ps, l.search, 9, shell->search_focus ? COLOR_ACCENT : COLOR_EDGE);
    theme_round(ps, box(17, l.search.yBottom + 1, l.width - 34, 26), 8, COLOR_SURFACE);
    theme_text(ps, box(26, l.search.yBottom, l.width - 52, 28),
               shell->search[0] ? shell->search : (shell->view == VIEW_APPS ? "Search applications" : "Search this workspace"),
               shell->search[0] ? COLOR_TEXT : COLOR_MUTED, DT_LEFT);

    if (shell->view == VIEW_TASKS) {
        theme_text(ps, box(16, l.height - 139, 85, 24), "Workspaces", COLOR_MUTED, DT_LEFT);
        number[1] = '\0';
        for (i = 0; i < WORKSPACE_COUNT; ++i) {
            number[0] = (char)('1' + i);
            theme_chip(ps, space_button(&l, i), number, shell->workspace == i);
        }
    }
    for (i = 0; i < l.page && shell->first + i < count; ++i) {
        int entry = shell->first + i;
        RECTL rect = tile(&l, i);
        BOOL selected = entry == shell->selection;
        theme_round(ps, rect, 12, selected ? COLOR_ACCENT : COLOR_EDGE);
        theme_round(ps, box(rect.xLeft + 1, rect.yBottom + 1, l.tile_width - 2, l.tile_height - 2),
                    11, selected ? COLOR_HOVER : COLOR_TILE);
        if (shell->view == VIEW_APPS)
            draw_app(ps, rect, &shell->apps[indices[entry]]);
        else
            draw_task(shell, ps, rect, &shell->tasks[indices[entry]]);
    }
    if (!count)
        theme_text(ps, box(16, l.top - 54, l.width - 32, 44),
                   shell->search[0] ? "No matches" : "No open windows on this workspace", COLOR_MUTED, DT_CENTER);
    if (count > l.page) {
        end = text_decimal(status, shell->first + 1, 1);
        *end++ = '-';
        end = text_decimal(end, shell->first + i, 1);
        end = text_copy(end, " of ", sizeof(status) - (end - status));
        text_decimal(end, count, 1);
    } else {
        end = text_decimal(status, count, 1);
        text_copy(end, count == 1 ? " result" : " results", sizeof(status) - (end - status));
    }
    theme_text(ps, box(16, 2, l.width - 120, 22), hint, shell->notice[0] ? COLOR_ACCENT : COLOR_MUTED, DT_LEFT);
    theme_text(ps, box(l.width - 112, 2, 96, 22), status, COLOR_MUTED, DT_RIGHT);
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

static void choose(Shell *shell, int index, int action)
{
    BOOL success;
    if (action == ACTION_OPEN)
        overview_hide(shell);
    if (shell->view == VIEW_APPS) {
        success = app_activate(shell, &shell->apps[index]);
    } else {
        const Task *task = &shell->tasks[index];
        switch (action) {
        case ACTION_OPEN: success = tasks_activate(task); break;
        case ACTION_MINIMIZE: success = task->can_minimize && tasks_toggle_minimized(shell->anchor, task); break;
        case ACTION_MOVE: success = workspace_move_next(shell, task); break;
        default: success = workspace_snap(shell, task, action == ACTION_LEFT ? -1 : action == ACTION_RIGHT ? 1 : 0); break;
        }
    }
    if (success) {
        shell->notice[0] = '\0';
        if (action != ACTION_OPEN)
            refresh_tasks(shell);
    } else {
        text_copy(shell->notice, shell->view == VIEW_APPS ?
                  "Application could not be opened." : "Window action is unavailable.", sizeof(shell->notice));
        notify(shell, shell->notice);
        if (action == ACTION_OPEN)
            reveal(shell);
    }
    if (action != ACTION_OPEN)
        WinInvalidateRect(shell->overview, NULL, FALSE);
}

static void change_workspace(Shell *shell, int target)
{
    workspace_select(shell, target);
    preview_clear(shell);
    shell->selection = shell->first = 0;
    shell->notice[0] = '\0';
    WinInvalidateRect(shell->overview, NULL, FALSE);
}

static BOOL overview_key(Shell *shell, MPARAM mp1, MPARAM mp2)
{
    USHORT flags = SHORT1FROMMP(mp1), key = SHORT2FROMMP(mp2), character = SHORT1FROMMP(mp2);
    Layout l = layout_for(shell);
    int indices[MAX_TASKS], count = results(shell, indices), next = shell->selection, action = -1;
    size_t length = text_length(shell->search);
    if (flags & KC_KEYUP)
        return FALSE;
    if ((flags & KC_ALT) && character >= '1' && character < '1' + WORKSPACE_COUNT) {
        change_workspace(shell, character - '1');
        return TRUE;
    }
    if (flags & KC_VIRTUALKEY) {
        switch (key) {
        case VK_ESC: overview_hide(shell); return TRUE;
        case VK_F1: overview_show(shell, VIEW_APPS); return TRUE;
        case VK_F2: overview_show(shell, VIEW_TASKS); return TRUE;
        case VK_TAB: case VK_BACKTAB: shell->search_focus = !shell->search_focus; break;
        case VK_LEFT: --next; break;
        case VK_RIGHT: ++next; break;
        case VK_UP: next -= l.columns; break;
        case VK_DOWN: next += l.columns; break;
        case VK_PAGEUP: next -= l.page; break;
        case VK_PAGEDOWN: next += l.page; break;
        case VK_HOME: next = 0; break;
        case VK_END: next = count - 1; break;
        case VK_ENTER: case VK_NEWLINE: action = ACTION_OPEN; break;
        case VK_F3: action = ACTION_MINIMIZE; break;
        case VK_F5: action = ACTION_LEFT; break;
        case VK_F6: action = ACTION_RIGHT; break;
        case VK_F7: action = ACTION_UNSNAP; break;
        case VK_F8: action = ACTION_MOVE; break;
        case VK_F9: change_workspace(shell, (shell->workspace + 1) % WORKSPACE_COUNT); return TRUE;
        case VK_F10: change_workspace(shell, (shell->workspace + WORKSPACE_COUNT - 1) % WORKSPACE_COUNT); return TRUE;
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
    if (action >= 0) {
        if (count && shell->selection < count && (action == ACTION_OPEN || shell->view == VIEW_TASKS))
            choose(shell, indices[shell->selection], action);
        return TRUE;
    }
    if ((flags & (KC_CHAR | KC_ALT | KC_CTRL)) == KC_CHAR && character >= ' ' && character <= '~' &&
        length + 1 < sizeof(shell->search)) {
        shell->search[length] = (char)character;
        shell->search[length + 1] = '\0';
        shell->first = next = 0;
        shell->search_focus = TRUE;
    }
    shell->notice[0] = '\0';
    select_result(shell, next, results(shell, indices), &l);
    WinInvalidateRect(shell->overview, NULL, FALSE);
    return TRUE;
}

static void overview_click(Shell *shell, LONG x, LONG y)
{
    Layout l = layout_for(shell);
    int indices[MAX_TASKS], count, i, action;
    if (hit(l.close, x, y)) {
        overview_hide(shell);
        return;
    }
    if (hit(l.apps, x, y) || hit(l.windows, x, y)) {
        overview_show(shell, hit(l.apps, x, y) ? VIEW_APPS : VIEW_TASKS);
        return;
    }
    if (hit(l.search, x, y)) {
        shell->search_focus = TRUE;
        WinInvalidateRect(shell->overview, NULL, FALSE);
        return;
    }
    if (shell->view == VIEW_TASKS)
        for (i = 0; i < WORKSPACE_COUNT; ++i)
            if (hit(space_button(&l, i), x, y)) {
                change_workspace(shell, i);
                return;
            }
    count = results(shell, indices);
    for (i = 0; i < l.page && shell->first + i < count; ++i) {
        RECTL rect = tile(&l, i);
        if (hit(rect, x, y)) {
            int selected = shell->first + i;
            int index = indices[selected];
            shell->selection = selected;
            shell->search_focus = FALSE;
            if (shell->view == VIEW_TASKS && shell->tasks[index].can_minimize) {
                int limit = shell->tasks[index].workspace >= 0 ? ACTION_MOVE : ACTION_MINIMIZE;
                for (action = ACTION_MINIMIZE; action <= limit; ++action)
                    if (hit(action_button(rect, action), x, y)) {
                        choose(shell, index, action);
                        return;
                    }
            }
            choose(shell, index, ACTION_OPEN);
            return;
        }
    }
}

void overview_position(Shell *shell, ULONG flags)
{
    Layout l = layout_for(shell);
    int indices[MAX_TASKS];
    select_result(shell, shell->selection, results(shell, indices), &l);
    WinSetWindowPos(shell->overview_frame, HWND_TOP, (shell->width - l.width) / 2,
                    shell->height - PANEL_HEIGHT - l.height - 8, l.width, l.height, SWP_MOVE | SWP_SIZE | flags);
}

void overview_show(Shell *shell, View view)
{
    shell->view = view;
    shell->first = shell->selection = 0;
    shell->search[0] = shell->notice[0] = '\0';
    shell->search_focus = TRUE;
    preview_clear(shell);
    if (view == VIEW_TASKS) {
        tasks_refresh(shell);
        if (!WinIsWindowVisible(shell->overview_frame))
            preview_capture(shell);
    }
    reveal(shell);
}

void overview_hide(Shell *shell)
{
    WinStopTimer(shell->anchor, shell->overview, OVERVIEW_TIMER);
    WinShowWindow(shell->overview_frame, FALSE);
    preview_clear(shell);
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
    shell->overview_frame = WinCreateStdWindow(HWND_DESKTOP, 0, &flags, "InvarWarpOverview", "InvarWarp Activities",
                                              0, NULLHANDLE, 0, &shell->overview);
    if (!shell->overview_frame || !shell->overview)
        return FALSE;
    WinSetWindowPtr(shell->overview, 0, shell);
    theme_font(shell->overview);
    return TRUE;
}
