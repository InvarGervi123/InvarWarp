#include "warp.h"
#include "text.h"

static Shell shell;

static void first_argument(const char *command, char *argument, size_t capacity)
{
    char end = ' ';
    size_t length = 0;
    /* The PIB stores the program name and the arguments as adjacent strings. */
    command += text_length(command) + 1;
    while (*command == ' ' || *command == '\t')
        ++command;
    if (*command == '"') {
        end = '"';
        ++command;
    }
    while (*command && *command != end && (end == '"' || *command != '\t')) {
        if (length + 1 == capacity) {
            argument[0] = '\0';
            return;
        }
        argument[length++] = *command++;
    }
    argument[length] = '\0';
}

static int run_shell(void)
{
    HMQ queue;
    QMSG message;
    HMTX instance;
    APIRET instance_error;
    int status = 1;
    char executable[CCHMAXPATH] = "";
    char config[CCHMAXPATH];
    char argument[CCHMAXPATH] = "";
    PTIB thread;
    PPIB process;
    char *cursor, *name = NULL;

    shell.anchor = WinInitialize(0);
    if (!shell.anchor)
        return status;
    queue = WinCreateMsgQueue(shell.anchor, 0);
    if (!queue) {
        WinTerminate(shell.anchor);
        return status;
    }
    text_copy(config, "INVAR.CFG", sizeof(config));
    if (DosGetInfoBlocks(&thread, &process) == 0 && process) {
        if (process->pib_pchcmd)
            first_argument(process->pib_pchcmd, argument, sizeof(argument));
        if (DosQueryModuleName(process->pib_hmte, sizeof(executable), executable) == 0) {
            for (cursor = executable; *cursor; ++cursor)
                if (*cursor == '\\')
                    name = cursor + 1;
            if (name && (size_t)(name - executable) + sizeof("INVAR.CFG") <= sizeof(config)) {
                size_t prefix = name - executable;
                bytes_copy(config, executable, prefix);
                text_copy(config + prefix, "INVAR.CFG", sizeof(config) - prefix);
            }
        }
    }
    if (text_equal_folded(argument, "/install")) {
        status = install_from_media(executable, config);
        goto finish;
    }
    if (text_equal_folded(argument, "/recover")) {
        status = startup_recover();
        goto finish;
    }
    instance_error = DosCreateMutexSem(INSTANCE_SEM, &instance, 0, FALSE);
    if (instance_error) {
        if (instance_error == ERROR_DUPLICATE_NAME)
            status = 0;
        else
            WinMessageBox(HWND_DESKTOP, HWND_DESKTOP, "The InvarWarp instance lock is unavailable.",
                          "InvarWarp", 0, MB_OK | MB_WARNING);
        goto finish;
    }
    DosError(FERR_DISABLEHARDERR);
    text_copy(shell.executable, executable, sizeof(shell.executable));
    preferences_open(&shell);
    apps_load(&shell, argument[0] ? argument : config);
    if (!panel_create(&shell) || !overview_create(&shell) || !desktop_create(&shell) ||
        !files_create(&shell) || !settings_create(&shell)) {
        WinMessageBox(HWND_DESKTOP, HWND_DESKTOP, "Could not create the Presentation Manager windows.",
                      "InvarWarp", 0, MB_OK | MB_ERROR);
        goto cleanup;
    }

    desktop_position(&shell);
    panel_position(&shell, SWP_SHOW | SWP_ZORDER);
    while (WinGetMsg(shell.anchor, &message, NULLHANDLE, 0, 0))
        WinDispatchMsg(shell.anchor, &message);
    status = 0;

cleanup:
    if (shell.desktop_task_count || shell.desktop_files || shell.desktop_settings)
        tasks_toggle_desktop(&shell);
    workspace_release(&shell);
    preview_clear(&shell);
    if (shell.settings_frame)
        WinDestroyWindow(shell.settings_frame);
    if (shell.files_frame)
        WinDestroyWindow(shell.files_frame);
    if (shell.desktop_frame)
        WinDestroyWindow(shell.desktop_frame);
    if (shell.overview_frame)
        WinDestroyWindow(shell.overview_frame);
    if (shell.panel_frame)
        WinDestroyWindow(shell.panel_frame);
    if (shell.profile)
        PrfCloseProfile(shell.profile);
    DosCloseMutexSem(instance);
finish:
    WinDestroyMsgQueue(queue);
    WinTerminate(shell.anchor);
    return status;
}

/* The LX loader supplies the stack and zero-initializes static storage. */
void invar_entry(void)
{
    DosExit(EXIT_PROCESS, run_shell());
}
