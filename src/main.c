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
    if (DosCreateMutexSem(INSTANCE_SEM, &instance, 0, FALSE) != 0) {
        WinMessageBox(HWND_DESKTOP, HWND_DESKTOP, "InvarWarp is already running or its instance lock is unavailable.",
                      "InvarWarp", 0, MB_OK | MB_WARNING);
        goto finish;
    }
    apps_load(&shell, argument[0] ? argument : config);
    if (!panel_create(&shell) || !overview_create(&shell)) {
        WinMessageBox(HWND_DESKTOP, HWND_DESKTOP, "Could not create the Presentation Manager windows.",
                      "InvarWarp", 0, MB_OK | MB_ERROR);
        goto cleanup;
    }

    panel_position(&shell, SWP_SHOW | SWP_ZORDER);
    while (WinGetMsg(shell.anchor, &message, NULLHANDLE, 0, 0))
        WinDispatchMsg(shell.anchor, &message);
    status = 0;

cleanup:
    if (shell.overview_frame)
        WinDestroyWindow(shell.overview_frame);
    if (shell.panel_frame)
        WinDestroyWindow(shell.panel_frame);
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
