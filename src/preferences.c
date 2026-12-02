#include "theme.h"
#include "text.h"

#define PREF_SECTION "InvarWarp"
#define STARTUP_ID "<INVARWARP_STARTUP>"

void preferences_open(Shell *shell)
{
    char profile[CCHMAXPATH];
    char *name = profile, *p;
    text_copy(profile, shell->executable, sizeof(profile));
    for (p = profile; *p; ++p)
        if (*p == '\\')
            name = p + 1;
    if (name != profile && (size_t)(name - profile) + sizeof("INVAR.INI") <= sizeof(profile)) {
        text_copy(name, "INVAR.INI", sizeof(profile) - (name - profile));
        shell->profile = PrfOpenProfile(shell->anchor, profile);
    }
    shell->light = shell->profile && PrfQueryProfileInt(shell->profile, PREF_SECTION, "Light", 0);
    shell->quiet = shell->profile && PrfQueryProfileInt(shell->profile, PREF_SECTION, "Quiet", 0);
    shell->modern_desktop = !shell->profile || PrfQueryProfileInt(shell->profile, PREF_SECTION, "Desktop", 1);
    theme_select(shell->light);
}

BOOL preferences_write(Shell *shell, const char *key, BOOL enabled)
{
    return shell->profile && PrfWriteProfileString(shell->profile, PREF_SECTION, key, enabled ? "1" : "0");
}

BOOL startup_enabled(void)
{
    return WinQueryObject(STARTUP_ID) != NULLHANDLE;
}

BOOL startup_set(Shell *shell, BOOL enabled)
{
    HOBJECT object = WinQueryObject(STARTUP_ID);
    char setup[CCHMAXPATH + 80], *end;
    const char *p;
    if (!enabled)
        return !object || WinDestroyObject(object);
    if (object)
        return TRUE;
    for (p = shell->executable; *p; ++p)
        if (*p == ';' || *p == '^')
            return FALSE;
    if (!shell->executable[0] || !WinQueryObject("<WP_START>"))
        return FALSE;
    end = text_copy(setup, "OBJECTID=" STARTUP_ID ";PROGTYPE=PM;EXENAME=", sizeof(setup));
    end = text_copy(end, shell->executable, sizeof(setup) - (end - setup));
    text_copy(end, ";", sizeof(setup) - (end - setup));
    return WinCreateObject("WPProgram", "InvarWarp", setup, "<WP_START>", CO_FAILIFEXISTS) != NULLHANDLE;
}

int startup_recover(void)
{
    BOOL disabled = startup_set(NULL, FALSE);
    APIRET stopped = stop_installed_shell();
    if (!disabled || stopped) {
        WinMessageBox(HWND_DESKTOP, HWND_DESKTOP, "Recovery could not remove the startup entry or close the running shell.",
                      "InvarWarp Recovery", 0, MB_OK | MB_WARNING);
        return 1;
    }
    apps_open_desktop();
    return 0;
}

void notify(Shell *shell, const char *text)
{
    int i;
    DATETIME now;
    Notification *item;
    if (shell->notification_count < NOTIFICATION_COUNT)
        ++shell->notification_count;
    for (i = shell->notification_count - 1; i > 0; --i)
        shell->notifications[i] = shell->notifications[i - 1];
    item = &shell->notifications[0];
    text_copy(item->text, text, sizeof(item->text));
    item->time[0] = '\0';
    if (DosGetDateTime(&now) == 0 && now.hours < 24 && now.minutes < 60) {
        char *end = text_decimal(item->time, now.hours, 2);
        *end++ = ':';
        text_decimal(end, now.minutes, 2);
    }
    item->unread = TRUE;
    if (shell->panel)
        WinInvalidateRect(shell->panel, NULL, FALSE);
    if (shell->settings)
        WinInvalidateRect(shell->settings, NULL, FALSE);
}

void notify_error(Shell *shell, const char *action, APIRET code)
{
    char message[96], *end;
    end = text_copy(message, action, 65);
    end = text_copy(end, " (OS/2 error ", sizeof(message) - (end - message));
    end = text_decimal(end, code, 1);
    text_copy(end, ")", sizeof(message) - (end - message));
    notify(shell, message);
}

int notify_unread(const Shell *shell)
{
    int i, count = 0;
    for (i = 0; i < shell->notification_count; ++i)
        if (shell->notifications[i].unread)
            ++count;
    return count;
}
