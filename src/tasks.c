#include "warp.h"
#include "text.h"

static BOOL query_state(HWND desktop, HWND window, PSWP position)
{
    return window && WinQueryWindow(window, QW_PARENT) == desktop &&
        WinWindowFromID(window, FID_MINMAX) && WinQueryWindowPos(window, position);
}

void tasks_refresh(Shell *shell)
{
    PSWBLOCK block;
    ULONG count, capacity, bytes, i;
    HWND desktop = WinQueryDesktopWindow(shell->anchor, NULLHANDLE);

    count = WinQuerySwitchList(shell->anchor, NULL, 0);
    if (count == 0) {
        shell->task_count = 0;
        return;
    }
    if (count > 4096)
        return;
    capacity = count + 16;
    bytes = offsetof(SWBLOCK, aswentry) + capacity * sizeof(SWENTRY);
    if (DosAllocMem((PPVOID)&block, bytes, PAG_COMMIT | PAG_READ | PAG_WRITE))
        return;
    block->cswentry = 0;
    WinQuerySwitchList(shell->anchor, block, bytes);
    count = block->cswentry < capacity ? block->cswentry : capacity;

    shell->task_count = 0;
    for (i = 0; i < count && shell->task_count < MAX_TASKS; ++i) {
        const SWENTRY *entry = &block->aswentry[i];
        const SWCNTRL *control = &entry->swctl;
        Task *task;
        SWP position;
        if (!entry->hswitch || !(control->uchVisibility & SWL_VISIBLE) ||
            control->hwnd == shell->panel_frame || control->hwnd == shell->overview_frame ||
            !control->szSwtitle[0])
            continue;

        task = &shell->tasks[shell->task_count++];
        task->entry = entry->hswitch;
        task->window = control->hwnd;
        text_copy(task->title, control->szSwtitle, sizeof(task->title));
        task->can_minimize = query_state(desktop, task->window, &position);
        task->minimized = task->can_minimize && (position.fl & SWP_MINIMIZE);
        task->program_type = control->bProgType;
    }
    DosFreeMem(block);
    workspaces_sync(shell);
}

static BOOL current(HSWITCH entry, HWND window, PSWCNTRL control)
{
    return WinQuerySwitchEntry(entry, control) == 0 && control->hwnd == window;
}

BOOL task_frame(Shell *shell, HSWITCH entry, HWND window, PSWP position)
{
    SWCNTRL control;
    return current(entry, window, &control) &&
           query_state(WinQueryDesktopWindow(shell->anchor, NULLHANDLE), window, position);
}

BOOL tasks_activate(const Task *task)
{
    SWCNTRL control;
    return current(task->entry, task->window, &control) && WinSwitchToProgram(task->entry) == 0;
}

BOOL tasks_toggle_minimized(HAB anchor, const Task *task)
{
    SWCNTRL control;
    SWP position;
    if (!current(task->entry, task->window, &control) ||
        !query_state(WinQueryDesktopWindow(anchor, NULLHANDLE), control.hwnd, &position))
        return FALSE;
    if (position.fl & SWP_MINIMIZE)
        return WinSetWindowPos(control.hwnd, HWND_TOP, 0, 0, 0, 0, SWP_RESTORE | SWP_SHOW | SWP_ZORDER | SWP_ACTIVATE);
    return WinSetWindowPos(control.hwnd, NULLHANDLE, 0, 0, 0, 0, SWP_MINIMIZE | SWP_DEACTIVATE);
}

void tasks_toggle_desktop(Shell *shell)
{
    HWND desktop = WinQueryDesktopWindow(shell->anchor, NULLHANDLE);
    SWCNTRL control;
    SWP position;
    HSWITCH front = NULLHANDLE;
    int i;

    if (shell->desktop_task_count || shell->desktop_files || shell->desktop_settings) {
        /* Restore from back to front to preserve the switch-list order. */
        for (i = shell->desktop_task_count - 1; i >= 0; --i) {
            const DesktopWindow *window = &shell->desktop_tasks[i];
            const SWP *saved = &window->position;
            ULONG flags = SWP_SHOW | SWP_ZORDER;
            if (!current(window->entry, window->window, &control) || !query_state(desktop, control.hwnd, &position) ||
                !(position.fl & SWP_MINIMIZE))
                continue;
            flags |= (saved->fl & SWP_MAXIMIZE) ? SWP_MAXIMIZE : SWP_RESTORE | SWP_MOVE | SWP_SIZE;
            if (WinSetWindowPos(control.hwnd, HWND_TOP, saved->x, saved->y, saved->cx, saved->cy, flags))
                front = window->entry;
        }
        shell->desktop_task_count = 0;
        if (shell->desktop_files)
            WinShowWindow(shell->files_frame, TRUE);
        if (shell->desktop_settings)
            WinShowWindow(shell->settings_frame, TRUE);
        shell->desktop_files = shell->desktop_settings = FALSE;
        if (front)
            WinSwitchToProgram(front);
        return;
    }

    tasks_refresh(shell);
    shell->desktop_files = WinIsWindowVisible(shell->files_frame);
    shell->desktop_settings = WinIsWindowVisible(shell->settings_frame);
    if (shell->desktop_files)
        WinShowWindow(shell->files_frame, FALSE);
    if (shell->desktop_settings)
        WinShowWindow(shell->settings_frame, FALSE);
    for (i = 0; i < shell->task_count; ++i) {
        const Task *task = &shell->tasks[i];
        if (task->can_minimize && !task->minimized &&
            (task->workspace < 0 || task->workspace == shell->workspace) && WinIsWindowVisible(task->window) &&
            WinQueryWindowPos(task->window, &position) && tasks_toggle_minimized(shell->anchor, task)) {
            DesktopWindow *window = &shell->desktop_tasks[shell->desktop_task_count++];
            window->entry = task->entry;
            window->window = task->window;
            window->position = position;
        }
    }
    if (shell->modern_desktop)
        desktop_position(shell);
    else
        apps_open_desktop();
}
