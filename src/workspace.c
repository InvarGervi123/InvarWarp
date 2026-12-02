#include "warp.h"
#include "text.h"

static ManagedWindow *managed_window(Shell *shell, HSWITCH entry, HWND window)
{
    int i;
    for (i = 0; i < MAX_TASKS; ++i)
        if (shell->managed[i].in_use && shell->managed[i].entry == entry && shell->managed[i].window == window)
            return &shell->managed[i];
    return NULL;
}

static BOOL managed_frame(Shell *shell, ManagedWindow *window, PSWP position)
{
    PID process;
    TID thread;
    return WinQueryWindowProcess(window->window, &process, &thread) && process == window->process &&
           task_frame(shell, window->entry, window->window, position);
}

void workspaces_sync(Shell *shell)
{
    int i, j;
    SWP position;
    for (i = 0; i < MAX_TASKS; ++i) {
        ManagedWindow *window = &shell->managed[i];
        if (window->in_use && !managed_frame(shell, window, &position))
            window->in_use = FALSE;
    }
    for (i = 0; i < shell->task_count; ++i) {
        Task *task = &shell->tasks[i];
        ManagedWindow *window;
        PID process;
        TID thread;
        task->workspace = -1;
        if (!task->can_minimize || task->program_type != PROG_PM ||
            !WinQueryWindowProcess(task->window, &process, &thread))
            continue;
        window = managed_window(shell, task->entry, task->window);
        if (!window) {
            for (j = 0; j < MAX_TASKS && shell->managed[j].in_use; ++j)
                ;
            if (j == MAX_TASKS)
                continue;
            window = &shell->managed[j];
            bytes_zero(window, sizeof(*window));
            window->entry = task->entry;
            window->window = task->window;
            window->process = process;
            window->workspace = shell->workspace;
            window->in_use = TRUE;
        }
        task->workspace = window->workspace;
    }
}

static void park(Shell *shell, ManagedWindow *window)
{
    SWP position;
    if (!window->parked && managed_frame(shell, window, &position) &&
        !(position.fl & SWP_MINIMIZE) && WinIsWindowVisible(window->window))
        window->parked = WinSetWindowPos(window->window, NULLHANDLE, 0, 0, 0, 0,
                                         SWP_HIDE | SWP_DEACTIVATE);
}

static void unpark(Shell *shell, ManagedWindow *window)
{
    SWP position;
    if (window->parked && (!managed_frame(shell, window, &position) ||
        WinSetWindowPos(window->window, NULLHANDLE, 0, 0, 0, 0, SWP_SHOW)))
        window->parked = FALSE;
}

void workspace_select(Shell *shell, int workspace)
{
    int i;
    if (workspace < 0 || workspace >= WORKSPACE_COUNT || workspace == shell->workspace)
        return;
    tasks_refresh(shell);
    shell->workspace = workspace;
    for (i = 0; i < MAX_TASKS; ++i) {
        ManagedWindow *window = &shell->managed[i];
        if (window->in_use && window->workspace != workspace)
            park(shell, window);
    }
    for (i = 0; i < MAX_TASKS; ++i) {
        ManagedWindow *window = &shell->managed[i];
        if (window->in_use && window->workspace == workspace)
            unpark(shell, window);
    }
    tasks_refresh(shell);
    WinInvalidateRect(shell->panel, NULL, FALSE);
    WinInvalidateRect(shell->overview, NULL, FALSE);
    if (shell->desktop)
        WinInvalidateRect(shell->desktop, NULL, FALSE);
}

void workspace_follow_focus(Shell *shell)
{
    HWND active = WinQueryActiveWindow(HWND_DESKTOP);
    int i;
    for (i = 0; active && i < MAX_TASKS; ++i) {
        ManagedWindow *window = &shell->managed[i];
        SWP position;
        if (window->in_use && window->window == active && window->workspace != shell->workspace &&
            managed_frame(shell, window, &position)) {
            workspace_select(shell, window->workspace);
            break;
        }
    }
}

BOOL workspace_move_next(Shell *shell, const Task *task)
{
    ManagedWindow *window = managed_window(shell, task->entry, task->window);
    SWP position;
    if (!window || !managed_frame(shell, window, &position))
        return FALSE;
    window->workspace = (window->workspace + 1) % WORKSPACE_COUNT;
    if (window->workspace != shell->workspace)
        park(shell, window);
    else
        unpark(shell, window);
    return TRUE;
}

BOOL workspace_snap(Shell *shell, const Task *task, int side)
{
    ManagedWindow *window = managed_window(shell, task->entry, task->window);
    SWP position, saved;
    ULONG flags = SWP_MOVE | SWP_SIZE | SWP_SHOW;
    LONG half = shell->width / 2;
    LONG bottom = 24;
    if (!window || window->workspace != shell->workspace || !managed_frame(shell, window, &position))
        return FALSE;
    if (side == 0) {
        if (!window->snapped)
            return FALSE;
        saved = window->original;
        if (saved.fl & SWP_MAXIMIZE)
            flags = SWP_MAXIMIZE | SWP_SHOW;
        if (!WinSetWindowPos(window->window, NULLHANDLE, saved.x, saved.y, saved.cx, saved.cy, flags))
            return FALSE;
        window->snapped = FALSE;
        return TRUE;
    }
    saved = position;
    if (position.fl & (SWP_MAXIMIZE | SWP_MINIMIZE)) {
        if (!WinSetWindowPos(window->window, NULLHANDLE, 0, 0, 0, 0, SWP_RESTORE | SWP_SHOW))
            return FALSE;
        if ((position.fl & SWP_MINIMIZE) && !WinQueryWindowPos(window->window, &saved))
            return FALSE;
    }
    if (!WinSetWindowPos(window->window, NULLHANDLE, side < 0 ? 0 : half, bottom,
                         side < 0 ? half : shell->width - half, shell->height - PANEL_HEIGHT - bottom, flags))
        return FALSE;
    if (!window->snapped)
        window->original = saved;
    window->snapped = TRUE;
    return TRUE;
}

void workspace_release(Shell *shell)
{
    int i;
    for (i = 0; i < MAX_TASKS; ++i)
        if (shell->managed[i].in_use)
            unpark(shell, &shell->managed[i]);
}
