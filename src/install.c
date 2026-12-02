#include "warp.h"
#include "text.h"

static HWND find_panel(void)
{
    HENUM enumeration = WinBeginEnumWindows(HWND_DESKTOP);
    HWND frame, client, panel = NULLHANDLE;
    char name[40];
    if (!enumeration)
        return NULLHANDLE;
    while ((frame = WinGetNextWindow(enumeration)) != NULLHANDLE) {
        client = WinWindowFromID(frame, FID_CLIENT);
        if (!client)
            client = frame;
        if (WinQueryClassName(client, sizeof(name), name) && text_equal_folded(name, PANEL_CLASS)) {
            panel = client;
            break;
        }
    }
    WinEndEnumWindows(enumeration);
    return panel;
}

APIRET stop_installed_shell(void)
{
    HMTX instance = NULLHANDLE;
    HWND panel;
    BOOL requested = FALSE;
    APIRET result;
    int attempt;
    for (attempt = 0; attempt < 50; ++attempt) {
        result = DosOpenMutexSem(INSTANCE_SEM, &instance);
        if (result == ERROR_SEM_NOT_FOUND) {
            if (requested)
                DosSleep(100); /* Let OS/2 release the old executable image. */
            return 0;
        }
        if (result)
            return result;
        DosCloseMutexSem(instance);
        instance = NULLHANDLE;
        if (!requested && (panel = find_panel()) != NULLHANDLE)
            requested = WinPostMsg(panel, WM_CLOSE, 0, 0);
        DosSleep(100);
    }
    return ERROR_TIMEOUT;
}

static APIRET replace_binary(const char *target, const char *staging, const char *backup)
{
    APIRET result;
    FILESTATUS3 info;
    BOOL saved = FALSE;
    result = DosQueryPathInfo(target, FIL_STANDARD, &info, sizeof(info));
    if (!result) {
        result = DosDelete(backup);
        if (!result || result == ERROR_FILE_NOT_FOUND)
            result = DosMove(target, backup);
        if (result)
            return result;
        saved = TRUE;
    } else if (result != ERROR_FILE_NOT_FOUND) {
        return result;
    }
    result = DosMove(staging, target);
    if (result && saved)
        DosMove(backup, target);
    return result;
}

int install_from_media(const char *source, const char *config)
{
    char directory[] = "C:\\INVARW";
    char target[] = "C:\\INVARW\\INVAR.EXE";
    char target_config[] = "C:\\INVARW\\INVAR.CFG";
    char target_recovery[] = "C:\\INVARW\\RECOVER.CMD";
    char media_recovery[CCHMAXPATH];
    char staging[] = "C:\\INVARW\\INVAR.NEW";
    char backup[] = "C:\\INVARW\\INVAR.BAK";
    ULONG boot_drive;
    HMTX lock;
    APIRET result;
    FILESTATUS3 info;
    PROGDETAILS details;
    const char *step = "find the OS/2 boot drive";
    char message[120];
    char *end, *p, *leaf = NULL;

    result = DosQuerySysInfo(QSV_BOOT_DRIVE, QSV_BOOT_DRIVE, &boot_drive, sizeof(boot_drive));
    if (result)
        goto error;
    if (boot_drive < 1 || boot_drive > 26) {
        result = ERROR_INVALID_DRIVE;
        goto error;
    }
    directory[0] = target[0] = target_config[0] = target_recovery[0] =
        staging[0] = backup[0] = (char)('A' + boot_drive - 1);
    if (!source[0] || text_equal_folded(source, target)) {
        WinMessageBox(HWND_DESKTOP, HWND_DESKTOP, "Run INSTALL.CMD from the InvarWarp floppy.",
                      "InvarWarp Setup", 0, MB_OK | MB_WARNING);
        return 1;
    }

    step = "acquire the setup lock";
    result = DosCreateMutexSem("\\SEM32\\INVARWARP.INSTALL", &lock, 0, FALSE);
    if (result)
        goto error;
    step = "prepare the InvarWarp directory";
    result = DosQueryPathInfo(directory, FIL_STANDARD, &info, sizeof(info));
    if (result == ERROR_FILE_NOT_FOUND || result == ERROR_PATH_NOT_FOUND)
        result = DosCreateDir(directory, NULL);
    else if (!result && !(info.attrFile & FILE_DIRECTORY))
        result = ERROR_ACCESS_DENIED;
    if (result)
        goto unlock;

    step = "copy the launcher configuration";
    result = DosQueryPathInfo(target_config, FIL_STANDARD, &info, sizeof(info));
    if (result == ERROR_FILE_NOT_FOUND)
        result = DosCopy(config, target_config, 0);
    if (result)
        goto unlock;

    text_copy(media_recovery, config, sizeof(media_recovery));
    for (p = media_recovery; *p; ++p)
        if (*p == '\\')
            leaf = p + 1;
    if (leaf && (size_t)(leaf - media_recovery) + sizeof("RECOVER.CMD") <= sizeof(media_recovery)) {
        text_copy(leaf, "RECOVER.CMD", sizeof(media_recovery) - (leaf - media_recovery));
        step = "copy the recovery command";
        result = DosCopy(media_recovery, target_recovery, DCPY_EXISTING);
        if (result && result != ERROR_FILE_NOT_FOUND)
            goto unlock;
    }

    step = "stage the executable";
    result = DosCopy(source, staging, DCPY_EXISTING);
    if (result)
        goto unlock;

    step = "close the running InvarWarp shell";
    result = stop_installed_shell();
    if (result)
        goto unlock;

    step = "install the executable";
    result = replace_binary(target, staging, backup);
    if (result)
        goto unlock;

    bytes_zero(&details, sizeof(details));
    details.Length = sizeof(details);
    details.progt.progc = PROG_PM;
    details.progt.fbVisible = SHE_VISIBLE;
    details.pszExecutable = target;
    details.pszStartupDir = directory;
    if (!WinStartApp(NULLHANDLE, &details, NULL, NULL, 0)) {
        step = "launch the installed shell";
        result = ERROR_OPEN_FAILED;
    }

unlock:
    DosCloseMutexSem(lock);
    if (!result)
        return 0;
error:
    end = text_copy(message, "Could not ", sizeof(message));
    end = text_copy(end, step, sizeof(message) - (end - message));
    end = text_copy(end, " (OS/2 error ", sizeof(message) - (end - message));
    end = text_decimal(end, result, 1);
    text_copy(end, ").", sizeof(message) - (end - message));
    WinMessageBox(HWND_DESKTOP, HWND_DESKTOP, message, "InvarWarp Setup", 0, MB_OK | MB_ERROR);
    return 1;
}
