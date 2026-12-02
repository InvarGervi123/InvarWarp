#include "warp.h"
#include "text.h"

static BOOL open_object(const char *id)
{
    HOBJECT object = WinQueryObject(id);
    return object && WinOpenObject(object, OPEN_DEFAULT, TRUE);
}

BOOL apps_open_desktop(void)
{
    return open_object("<WP_DESKTOP>");
}

static void add_app(Shell *shell, const char *title, const char *detail,
                    const char *target, Icon icon, PROGCATEGORY type)
{
    App *app;
    if (shell->app_count == MAX_APPS || !*title || !*target ||
        text_length(title) >= sizeof(app->title) || text_length(detail) >= sizeof(app->detail) ||
        text_length(target) >= sizeof(app->target))
        return;

    app = &shell->apps[shell->app_count++];
    text_copy(app->title, title, sizeof(app->title));
    text_copy(app->detail, detail, sizeof(app->detail));
    text_copy(app->target, target, sizeof(app->target));
    app->icon = icon;
    app->program_type = type;
}

static void add_config_line(Shell *shell, char *line)
{
    char *detail = line, *target;
    size_t length;
    if (line[0] == '#')
        return;
    while (*detail && *detail != '|')
        ++detail;
    if (!*detail)
        return;
    *detail++ = '\0';
    target = detail;
    while (*target && *target != '|')
        ++target;
    if (!*target)
        return;
    *target++ = '\0';
    length = text_length(target);
    if ((*target == '<' && length > 1 && target[length - 1] == '>') ||
        (length > 3 && target[1] == ':' && target[2] == '\\'))
        add_app(shell, line, detail, target, ICON_APPS, PROG_DEFAULT);
}

static void load_config(Shell *shell, const char *config)
{
    char line[512], chunk[1024];
    HFILE file;
    ULONG action, received, i;
    size_t length = 0;
    BOOL invalid = FALSE;
    if (DosOpen(config, &file, &action, 0, FILE_NORMAL, OPEN_ACTION_OPEN_IF_EXISTS,
                OPEN_ACCESS_READONLY | OPEN_SHARE_DENYNONE | OPEN_FLAGS_FAIL_ON_ERROR, NULL))
        return;
    while (shell->app_count < MAX_APPS &&
           DosRead(file, chunk, sizeof(chunk), &received) == 0 && received) {
        for (i = 0; i < received && shell->app_count < MAX_APPS; ++i) {
            char c = chunk[i];
            if (c == '\r')
                continue;
            if (c == '\n') {
                if (!invalid) {
                    line[length] = '\0';
                    add_config_line(shell, line);
                }
                length = 0;
                invalid = FALSE;
            } else if (!c || length == sizeof(line) - 1) {
                invalid = TRUE;
            } else if (!invalid) {
                line[length++] = c;
            }
        }
    }
    if (!invalid && length && shell->app_count < MAX_APPS) {
        line[length] = '\0';
        add_config_line(shell, line);
    }
    DosClose(file);
}

void apps_load(Shell *shell, const char *config)
{
    ULONG boot_drive = 0;
    char editor[] = "C:\\OS2\\E.EXE";

    if (DosQuerySysInfo(QSV_BOOT_DRIVE, QSV_BOOT_DRIVE, &boot_drive, sizeof(boot_drive)) == 0 &&
        boot_drive >= 1 && boot_drive <= 26)
        editor[0] = (char)('A' + boot_drive - 1);

    add_app(shell, "Text Editor", "Write and edit plain text", editor, ICON_EDITOR, PROG_PM);
    add_app(shell, "OS/2 Command Prompt", "Open a windowed command session", "<WP_OS2WIN>", ICON_TERMINAL, PROG_DEFAULT);
    add_app(shell, "Drives", "Browse disks and folders", "<WP_DRIVES>", ICON_FOLDER, PROG_DEFAULT);
    add_app(shell, "System Setup", "Open Workplace Shell settings", "<WP_CONFIG>", ICON_SETTINGS, PROG_DEFAULT);
    add_app(shell, "Programs", "Browse installed Workplace Shell programs", "<WP_PROGRAMSFOLDER>", ICON_APPS, PROG_DEFAULT);
    if (WinQueryObject("<WP_DOSWIN>"))
        add_app(shell, "DOS Window", "Open a windowed DOS session", "<WP_DOSWIN>", ICON_TERMINAL, PROG_DEFAULT);
    if (WinQueryObject("<WP_WIN2WIN>"))
        add_app(shell, "WIN-OS/2 Window", "Open a windowed Windows session", "<WP_WIN2WIN>", ICON_TASKS, PROG_DEFAULT);

    load_config(shell, config);
}

BOOL apps_launch(const App *app)
{
    PROGDETAILS details;
    if (app->target[0] == '<')
        return open_object(app->target);

    bytes_zero(&details, sizeof(details));
    details.Length = sizeof(details);
    details.progt.progc = app->program_type;
    details.progt.fbVisible = SHE_VISIBLE;
    details.pszTitle = (PSZ)app->title;
    details.pszExecutable = (PSZ)app->target;
    return WinStartApp(NULLHANDLE, &details, NULL, NULL, 0) != NULLHANDLE;
}
