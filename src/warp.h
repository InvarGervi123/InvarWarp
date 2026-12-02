#ifndef INVAR_WARP_H
#define INVAR_WARP_H

#define INCL_DOSPROCESS
#define INCL_DOSMISC
#define INCL_DOSMODULEMGR
#define INCL_DOSSEMAPHORES
#define INCL_DOSFILEMGR
#define INCL_DOSMEMMGR
#define INCL_DOSERRORS
#define INCL_WIN
#define INCL_GPI
#include <os2.h>

#ifndef OPEN_DEFAULT
#define OPEN_DEFAULT 0UL
#endif

#define PANEL_HEIGHT 36
#define PANEL_TIMER 1
#define OVERVIEW_TIMER 2
#define IW_REFRESH (WM_USER + 1)
#define MAX_APPS 48
#define MAX_TASKS 128
#define WORKSPACE_COUNT 4
#define NOTIFICATION_COUNT 8
#define INSTANCE_SEM "\\SEM32\\INVARWARP"
#define PANEL_CLASS "InvarWarpPanel"

typedef enum { VIEW_APPS, VIEW_TASKS } View;
typedef enum { ICON_APPS, ICON_TASKS, ICON_EDITOR, ICON_TERMINAL,
               ICON_FOLDER, ICON_SETTINGS, ICON_DESKTOP, ICON_BELL } Icon;
typedef enum { APP_EXTERNAL, APP_FILES, APP_SETTINGS } AppAction;

typedef struct {
    char title[72];
    char detail[80];
    char target[CCHMAXPATH];
    Icon icon;
    PROGCATEGORY program_type;
    AppAction action;
} App;

typedef struct {
    HSWITCH entry;
    HWND window;
    char title[MAXNAMEL + 1];
    BOOL minimized;
    BOOL can_minimize;
    PROGCATEGORY program_type;
    int workspace;
} Task;

typedef struct {
    HSWITCH entry;
    HWND window;
    PID process;
    int workspace;
    BOOL in_use, parked, snapped;
    SWP original;
} ManagedWindow;

typedef struct {
    HSWITCH entry;
    HWND window;
    SWP position;
} DesktopWindow;

typedef struct {
    char text[96];
    char time[6];
    BOOL unread;
} Notification;

typedef struct {
    HAB anchor;
    HWND panel_frame;
    HWND panel;
    HWND overview_frame;
    HWND overview;
    HWND desktop_frame, desktop;
    HWND files_frame, files;
    HWND settings_frame, settings;
    HINI profile;
    char executable[CCHMAXPATH];
    BOOL light, quiet, modern_desktop, quick_settings;
    BOOL desktop_files, desktop_settings;
    HDC preview_dc;
    HPS preview_ps;
    HBITMAP preview_bitmap;
    HWND preview_window;
    Notification notifications[NOTIFICATION_COUNT];
    int notification_count;
    LONG width, height;
    View view;
    int panel_focus;
    int selection, first;
    BOOL search_focus;
    unsigned long clock_minute;
    char search[48];
    char notice[96];
    App apps[MAX_APPS];
    int app_count;
    Task tasks[MAX_TASKS];
    int task_count;
    DesktopWindow desktop_tasks[MAX_TASKS];
    int desktop_task_count;
    ManagedWindow managed[MAX_TASKS];
    int workspace;
} Shell;

BOOL panel_create(Shell *shell);
BOOL overview_create(Shell *shell);
void overview_show(Shell *shell, View view);
void overview_hide(Shell *shell);
void overview_position(Shell *shell, ULONG flags);
void panel_position(Shell *shell, ULONG flags);

void apps_load(Shell *shell, const char *config);
BOOL apps_launch(const App *app);
BOOL apps_open_desktop(void);
BOOL apps_open_object(const char *id);
BOOL apps_open_path(const char *path);
BOOL app_activate(Shell *shell, const App *app);
int install_from_media(const char *executable, const char *config);
APIRET stop_installed_shell(void);

void preferences_open(Shell *shell);
BOOL preferences_write(Shell *shell, const char *key, BOOL enabled);
BOOL startup_enabled(void);
BOOL startup_set(Shell *shell, BOOL enabled);
int startup_recover(void);
void notify(Shell *shell, const char *text);
void notify_error(Shell *shell, const char *action, APIRET code);
int notify_unread(const Shell *shell);
BOOL desktop_create(Shell *shell);
void desktop_position(Shell *shell);
BOOL files_create(Shell *shell);
void files_show(Shell *shell);
BOOL settings_create(Shell *shell);
void settings_show(Shell *shell, BOOL quick);
void shell_refresh(Shell *shell);
void preview_capture(Shell *shell);
void preview_clear(Shell *shell);
BOOL preview_draw(const Shell *shell, HPS target, HWND window, RECTL rect);

void tasks_refresh(Shell *shell);
BOOL tasks_activate(const Task *task);
BOOL tasks_toggle_minimized(HAB anchor, const Task *task);
void tasks_toggle_desktop(Shell *shell);
void workspaces_sync(Shell *shell);
void workspace_select(Shell *shell, int workspace);
void workspace_release(Shell *shell);
BOOL workspace_move_next(Shell *shell, const Task *task);
BOOL workspace_snap(Shell *shell, const Task *task, int side);
void workspace_follow_focus(Shell *shell);
BOOL task_frame(Shell *shell, HSWITCH entry, HWND window, PSWP position);

#endif
