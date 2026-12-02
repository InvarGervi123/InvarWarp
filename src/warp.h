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
#define INSTANCE_SEM "\\SEM32\\INVARWARP"
#define PANEL_CLASS "InvarWarpPanel"

typedef enum { VIEW_APPS, VIEW_TASKS } View;
typedef enum { ICON_APPS, ICON_TASKS, ICON_EDITOR, ICON_TERMINAL,
               ICON_FOLDER, ICON_SETTINGS, ICON_DESKTOP } Icon;

typedef struct {
    char title[72];
    char detail[80];
    char target[CCHMAXPATH];
    Icon icon;
    PROGCATEGORY program_type;
} App;

typedef struct {
    HSWITCH entry;
    HWND window;
    char title[MAXNAMEL + 1];
    BOOL minimized;
    BOOL can_minimize;
} Task;

typedef struct {
    HSWITCH entry;
    HWND window;
    SWP position;
} DesktopWindow;

typedef struct {
    HAB anchor;
    HWND panel_frame;
    HWND panel;
    HWND overview_frame;
    HWND overview;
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
int install_from_media(const char *executable, const char *config);

void tasks_refresh(Shell *shell);
BOOL tasks_activate(const Task *task);
BOOL tasks_toggle_minimized(HAB anchor, const Task *task);
void tasks_toggle_desktop(Shell *shell);

#endif
