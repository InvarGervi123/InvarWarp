#include "theme.h"
#include "text.h"

#define FILES_CLASS "InvarWarpFiles"
#define MAX_FILES 256
#define FILE_ROW 25
#define SIDEBAR 112

enum { FILE_UP, FILE_NEW, FILE_RENAME, FILE_COPY, FILE_PASTE, FILE_TOOLS };
enum { EDIT_NONE, EDIT_PATH, EDIT_FOLDER, EDIT_RENAME };

typedef struct {
    char name[CCHMAXPATH];
    ULONG size;
    BOOL directory;
} FileEntry;

static struct {
    char path[CCHMAXPATH], edit[CCHMAXPATH], clipboard[CCHMAXPATH], clip_name[CCHMAXPATH];
    char status[96];
    FileEntry entries[MAX_FILES];
    int count, selection, first, mode;
    BOOL truncated;
    ULONG drives;
} browser;

static RECTL file_button(LONG height, int button)
{
    return box(SIDEBAR + 12 + button * 70, height - 67, 66, 24);
}

static RECTL location_bar(LONG width, LONG height)
{
    return box(SIDEBAR + 12, height - 37, width - SIDEBAR - 24, 28);
}

static RECTL list_row(LONG width, LONG height, int row)
{
    return box(SIDEBAR + 12, height - 109 - FILE_ROW * (row + 1), width - SIDEBAR - 24, FILE_ROW - 2);
}

static int page_size(LONG height)
{
    return height > 136 ? (height - 136) / FILE_ROW : 1;
}

static char fold_letter(char c)
{
    return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c;
}

static BOOL comes_first(const FileEntry *a, const FileEntry *b)
{
    const char *left = a->name, *right = b->name;
    if (a->directory != b->directory)
        return a->directory;
    while (*left && fold_letter(*left) == fold_letter(*right)) {
        ++left;
        ++right;
    }
    return (unsigned char)fold_letter(*left) < (unsigned char)fold_letter(*right);
}

static void sort_entries(void)
{
    int i, j;
    FileEntry row;
    for (i = 1; i < browser.count; ++i) {
        row = browser.entries[i];
        for (j = i; j > 0 && comes_first(&row, &browser.entries[j - 1]); --j)
            browser.entries[j] = browser.entries[j - 1];
        browser.entries[j] = row;
    }
}

static BOOL join_path(char *result, const char *base, const char *leaf)
{
    size_t length = text_length(base);
    BOOL slash = length && base[length - 1] != '\\';
    char *end;
    if (!length || length + slash + text_length(leaf) >= CCHMAXPATH)
        return FALSE;
    end = text_copy(result, base, CCHMAXPATH);
    if (slash)
        *end++ = '\\';
    text_copy(end, leaf, CCHMAXPATH - (end - result));
    return TRUE;
}

static void set_status(Shell *shell, const char *message, APIRET result)
{
    text_copy(browser.status, message, sizeof(browser.status));
    if (result)
        notify_error(shell, message, result);
    else
        notify(shell, message);
}

static BOOL read_folder(Shell *shell, const char *path)
{
    HDIR search = HDIR_CREATE;
    ULONG count = 1, drive;
    char pattern[CCHMAXPATH], canonical[CCHMAXPATH];
    FILEFINDBUF3 entry;
    FILESTATUS3 info;
    APIRET rc;
    if (text_length(path) < 3 || path[1] != ':' || path[2] != '\\') {
        set_status(shell, "Use an absolute path such as C:\\OS2.", 0);
        return FALSE;
    }
    rc = DosQueryPathInfo(path, FIL_QUERYFULLNAME, canonical, sizeof(canonical));
    if (!rc)
        rc = DosQueryPathInfo(canonical, FIL_STANDARD, &info, sizeof(info));
    if (rc || !(info.attrFile & FILE_DIRECTORY) || !join_path(pattern, canonical, "*")) {
        set_status(shell, "Folder could not be opened.", rc ? rc : ERROR_PATH_NOT_FOUND);
        return FALSE;
    }

    rc = DosFindFirst(pattern, &search, FILE_DIRECTORY | FILE_ARCHIVED | FILE_READONLY,
                      &entry, sizeof(entry), &count, FIL_STANDARD);
    if (rc && rc != ERROR_NO_MORE_FILES && rc != ERROR_FILE_NOT_FOUND) {
        set_status(shell, "Folder could not be listed.", rc);
        return FALSE;
    }
    browser.count = browser.selection = browser.first = 0;
    browser.truncated = FALSE;
    browser.status[0] = '\0';
    while (!rc && count) {
        if (!text_equal_folded(entry.achName, ".") && !text_equal_folded(entry.achName, "..")) {
            FileEntry *file;
            if (browser.count == MAX_FILES) {
                browser.truncated = TRUE;
                break;
            }
            file = &browser.entries[browser.count++];
            text_copy(file->name, entry.achName, sizeof(file->name));
            file->size = entry.cbFile;
            file->directory = (entry.attrFile & FILE_DIRECTORY) != 0;
        }
        count = 1;
        rc = DosFindNext(search, &entry, sizeof(entry), &count);
    }
    if (search != HDIR_CREATE)
        DosFindClose(search);
    if (rc && rc != ERROR_NO_MORE_FILES && rc != ERROR_FILE_NOT_FOUND)
        set_status(shell, "Directory listing was interrupted.", rc);
    text_copy(browser.path, canonical, sizeof(browser.path));
    DosQueryCurrentDisk(&drive, &browser.drives);
    sort_entries();
    return TRUE;
}

static BOOL valid_leaf(const char *name)
{
    if (!*name || text_equal_folded(name, ".") || text_equal_folded(name, ".."))
        return FALSE;
    while (*name) {
        switch (*name++) {
        case '\\': case '/': case ':': case '*': case '?': case '"':
        case '<': case '>': case '|': return FALSE;
        }
    }
    return TRUE;
}

static void open_selected(Shell *shell)
{
    FileEntry *item;
    char path[CCHMAXPATH];
    if (!browser.count || browser.selection >= browser.count)
        return;
    item = &browser.entries[browser.selection];
    if (!join_path(path, browser.path, item->name))
        return;
    if (item->directory)
        read_folder(shell, path);
    else if (!apps_open_path(path))
        set_status(shell, "OS/2 could not open the selected file.", 0);
}

static void parent_folder(Shell *shell)
{
    char parent[CCHMAXPATH], *p, *slash = NULL;
    text_copy(parent, browser.path, sizeof(parent));
    for (p = parent + 3; *p; ++p)
        if (*p == '\\')
            slash = p;
    if (p == parent + 3)
        return;
    if (slash)
        *slash = '\0';
    else
        parent[3] = '\0';
    read_folder(shell, parent);
}

static void start_edit(int mode, const char *initial)
{
    browser.mode = mode;
    text_copy(browser.edit, initial, sizeof(browser.edit));
    browser.status[0] = '\0';
}

static void finish_edit(Shell *shell)
{
    char target[CCHMAXPATH], source[CCHMAXPATH];
    APIRET rc;
    int mode = browser.mode;
    if (mode == EDIT_PATH) {
        if (read_folder(shell, browser.edit))
            browser.mode = EDIT_NONE;
        return;
    }
    if (!valid_leaf(browser.edit) || !join_path(target, browser.path, browser.edit)) {
        set_status(shell, "Enter a valid name for this folder.", 0);
        return;
    }
    if (mode == EDIT_FOLDER) {
        rc = DosCreateDir(target, NULL);
    } else {
        if (!browser.count || !join_path(source, browser.path, browser.entries[browser.selection].name))
            return;
        rc = DosMove(source, target);
    }
    if (!rc) {
        browser.mode = EDIT_NONE;
        read_folder(shell, browser.path);
    }
    set_status(shell, mode == EDIT_FOLDER ? (rc ? "Folder could not be created." : "Folder created.") :
               (rc ? "Item could not be renamed." : "Item renamed."), rc);
}

static void tool_action(Shell *shell, int tool)
{
    FileEntry *item = browser.count ? &browser.entries[browser.selection] : NULL;
    char destination[CCHMAXPATH];
    APIRET rc;
    switch (tool) {
    case FILE_UP: parent_folder(shell); break;
    case FILE_NEW: start_edit(EDIT_FOLDER, ""); break;
    case FILE_RENAME:
        if (item)
            start_edit(EDIT_RENAME, item->name);
        break;
    case FILE_COPY:
        if (item && !item->directory && join_path(browser.clipboard, browser.path, item->name)) {
            text_copy(browser.clip_name, item->name, sizeof(browser.clip_name));
            set_status(shell, "File ready to paste into another folder.", 0);
        } else {
            set_status(shell, "Select a file to copy.", 0);
        }
        break;
    case FILE_PASTE:
        if (browser.clipboard[0] && join_path(destination, browser.path, browser.clip_name)) {
            rc = DosCopy(browser.clipboard, destination, 0);
            if (!rc)
                read_folder(shell, browser.path);
            set_status(shell, rc ? "File could not be pasted." : "File copied.", rc);
        } else {
            set_status(shell, "Copy a file before pasting.", 0);
        }
        break;
    }
}

static void select_entry(int item, int rows)
{
    if (item >= browser.count)
        item = browser.count - 1;
    browser.selection = item < 0 ? 0 : item;
    if (browser.first > browser.selection)
        browser.first = browser.selection;
    if (browser.selection >= browser.first + rows)
        browser.first = browser.selection - rows + 1;
}

static RECTL drive_row(LONG height, int index)
{
    return box(12, height - 65 - 26 * index, SIDEBAR - 24, 23);
}

static void files_paint(HWND window)
{
    static const char *const tools[] = {"Up", "New folder", "Rename", "Copy", "Paste"};
    static const char *const prompts[] = {"", "Go to folder", "New folder name", "Rename to"};
    RECTL bounds;
    LONG width, height;
    int i, drive, row = 0, rows;
    char label[50], *end;
    HPS ps = WinBeginPaint(window, NULLHANDLE, NULL);
    WinQueryWindowRect(window, &bounds);
    width = bounds.xRight;
    height = bounds.yTop;
    rows = page_size(height);
    select_entry(browser.selection, rows);
    theme_begin(ps);
    theme_fill(ps, bounds, COLOR_PANEL);
    theme_fill(ps, box(0, 0, SIDEBAR, height), COLOR_SURFACE);
    theme_text(ps, box(12, height - 34, SIDEBAR - 24, 25), "Drives", COLOR_TEXT, DT_LEFT);
    for (drive = 0; drive < 26 && height - 65 - 26 * row > 26; ++drive) {
        if (!(browser.drives & (1UL << drive)))
            continue;
        label[0] = (char)('A' + drive);
        label[1] = ':';
        label[2] = '\0';
        theme_chip(ps, drive_row(height, row++), label, fold_letter(browser.path[0]) == 'a' + drive);
    }
    theme_round(ps, location_bar(width, height), 9, browser.mode ? COLOR_EDGE : COLOR_SURFACE);
    theme_text(ps, box(SIDEBAR + 22, height - 37, width - SIDEBAR - 44, 28),
               browser.mode ? browser.edit : browser.path, COLOR_TEXT, DT_LEFT);
    if (browser.mode) {
        theme_text(ps, box(SIDEBAR + 12, height - 67, width - SIDEBAR - 24, 24), prompts[browser.mode],
                   COLOR_ACCENT, DT_LEFT);
    } else {
        for (i = 0; i < FILE_TOOLS; ++i)
            theme_chip(ps, file_button(height, i), tools[i], FALSE);
    }
    theme_text(ps, box(SIDEBAR + 20, height - 104, width - SIDEBAR - 132, 23), "Name", COLOR_MUTED, DT_LEFT);
    theme_text(ps, box(width - 113, height - 104, 96, 23), "Size", COLOR_MUTED, DT_RIGHT);
    for (i = 0; i < rows && browser.first + i < browser.count; ++i) {
        int index = browser.first + i;
        const FileEntry *entry = &browser.entries[index];
        RECTL rect = list_row(width, height, i);
        theme_round(ps, rect, 5, index == browser.selection ? COLOR_HOVER : COLOR_TILE);
        theme_icon(ps, entry->directory ? ICON_FOLDER : ICON_EDITOR, rect.xLeft + 7, rect.yBottom + 4, COLOR_ACCENT);
        theme_text(ps, box(rect.xLeft + 33, rect.yBottom, width - SIDEBAR - 151, rect.yTop - rect.yBottom),
                   entry->name, COLOR_TEXT, DT_LEFT);
        if (entry->directory) {
            text_copy(label, "Folder", sizeof(label));
        } else {
            end = text_decimal(label, entry->size, 1);
            text_copy(end, " B", sizeof(label) - (end - label));
        }
        theme_text(ps, box(width - 113, rect.yBottom, 96, rect.yTop - rect.yBottom), label, COLOR_MUTED, DT_RIGHT);
    }
    if (!browser.count)
        theme_text(ps, list_row(width, height, 0), "No files in this folder", COLOR_MUTED, DT_CENTER);
    if (browser.truncated)
        text_copy(label, "First 256 entries", sizeof(label));
    else {
        end = text_decimal(label, browser.count, 1);
        text_copy(end, browser.count == 1 ? " item" : " items", sizeof(label) - (end - label));
    }
    theme_text(ps, box(SIDEBAR + 12, 2, width - SIDEBAR - 122, 22),
               browser.status[0] ? browser.status : "Enter opens    Ctrl+L changes location", COLOR_MUTED, DT_LEFT);
    theme_text(ps, box(width - 119, 2, 103, 22), label, COLOR_MUTED, DT_RIGHT);
    WinEndPaint(ps);
}

static BOOL files_key(Shell *shell, HWND window, MPARAM mp1, MPARAM mp2)
{
    USHORT flags = SHORT1FROMMP(mp1), key = SHORT2FROMMP(mp2), c = SHORT1FROMMP(mp2);
    UCHAR scan = CHAR4FROMMP(mp1);
    RECTL bounds;
    int rows, next = browser.selection;
    size_t length;
    if (flags & KC_KEYUP)
        return FALSE;
    WinQueryWindowRect(window, &bounds);
    rows = page_size(bounds.yTop);
    if (browser.mode) {
        length = text_length(browser.edit);
        if ((flags & KC_CTRL) && (c == 'a' || c == 'A' || c == 1 || scan == 0x1e))
            browser.edit[0] = '\0';
        else if ((flags & KC_VIRTUALKEY) && key == VK_ESC)
            browser.mode = EDIT_NONE;
        else if ((flags & KC_VIRTUALKEY) && (key == VK_ENTER || key == VK_NEWLINE))
            finish_edit(shell);
        else if ((flags & KC_VIRTUALKEY) && key == VK_BACKSPACE && length)
            browser.edit[length - 1] = '\0';
        else if ((flags & (KC_CHAR | KC_CTRL | KC_ALT)) == KC_CHAR && c >= ' ' && c != 127 && c < 256 &&
                 length + 1 < sizeof(browser.edit)) {
            browser.edit[length] = (char)c;
            browser.edit[length + 1] = '\0';
        }
        return TRUE;
    }
    if (flags & KC_CTRL) {
        if (c == 'l' || c == 'L' || c == 12 || scan == 0x26)
            start_edit(EDIT_PATH, browser.path);
        else if (c == 'c' || c == 'C' || c == 3 || scan == 0x2e)
            tool_action(shell, FILE_COPY);
        else if (c == 'v' || c == 'V' || c == 22 || scan == 0x2f)
            tool_action(shell, FILE_PASTE);
        else if (c == 'n' || c == 'N' || c == 14 || scan == 0x31)
            tool_action(shell, FILE_NEW);
        else
            return FALSE;
        return TRUE;
    }
    if (!(flags & KC_VIRTUALKEY))
        return FALSE;
    switch (key) {
    case VK_UP: --next; break;
    case VK_DOWN: ++next; break;
    case VK_PAGEUP: next -= rows; break;
    case VK_PAGEDOWN: next += rows; break;
    case VK_HOME: next = 0; break;
    case VK_END: next = browser.count - 1; break;
    case VK_ENTER: case VK_NEWLINE: open_selected(shell); return TRUE;
    case VK_BACKSPACE: parent_folder(shell); return TRUE;
    case VK_F2: tool_action(shell, FILE_RENAME); return TRUE;
    case VK_F5: read_folder(shell, browser.path); return TRUE;
    case VK_ESC: WinShowWindow(shell->files_frame, FALSE); return TRUE;
    default: return FALSE;
    }
    select_entry(next, rows);
    return TRUE;
}

static void files_click(Shell *shell, HWND window, LONG x, LONG y, BOOL open)
{
    RECTL bounds;
    int i, row = 0, rows;
    WinQueryWindowRect(window, &bounds);
    rows = page_size(bounds.yTop);
    if (hit(location_bar(bounds.xRight, bounds.yTop), x, y)) {
        if (!browser.mode)
            start_edit(EDIT_PATH, browser.path);
        return;
    }
    if (browser.mode)
        return;
    for (i = 0; i < FILE_TOOLS; ++i)
        if (hit(file_button(bounds.yTop, i), x, y)) {
            tool_action(shell, i);
            return;
        }
    for (i = 0; i < 26 && bounds.yTop - 65 - 26 * row > 26; ++i)
        if (browser.drives & (1UL << i)) {
            if (hit(drive_row(bounds.yTop, row++), x, y)) {
                char root[] = "C:\\";
                root[0] = (char)('A' + i);
                read_folder(shell, root);
                return;
            }
        }
    for (i = 0; i < rows && browser.first + i < browser.count; ++i)
        if (hit(list_row(bounds.xRight, bounds.yTop, i), x, y)) {
            select_entry(browser.first + i, rows);
            if (open)
                open_selected(shell);
            return;
        }
}

static MRESULT EXPENTRY files_proc(HWND window, ULONG message, MPARAM mp1, MPARAM mp2)
{
    Shell *shell = WinQueryWindowPtr(window, 0);
    if (!shell)
        return WinDefWindowProc(window, message, mp1, mp2);
    switch (message) {
    case WM_PAINT: files_paint(window); return 0;
    case WM_CHAR:
        if (files_key(shell, window, mp1, mp2)) {
            WinInvalidateRect(window, NULL, FALSE);
            return (MRESULT)TRUE;
        }
        break;
    case WM_BUTTON1CLICK:
    case WM_BUTTON1DBLCLK:
        files_click(shell, window, SHORT1FROMMP(mp1), SHORT2FROMMP(mp1), message == WM_BUTTON1DBLCLK);
        WinInvalidateRect(window, NULL, FALSE);
        return 0;
    case WM_CLOSE:
        browser.mode = EDIT_NONE;
        WinShowWindow(shell->files_frame, FALSE);
        return 0;
    }
    return WinDefWindowProc(window, message, mp1, mp2);
}

void files_show(Shell *shell)
{
    ULONG drive;
    SWP position;
    char root[] = "C:\\";
    if (!browser.path[0]) {
        if (DosQuerySysInfo(QSV_BOOT_DRIVE, QSV_BOOT_DRIVE, &drive, sizeof(drive)) == 0 && drive >= 1 && drive <= 26)
            root[0] = (char)('A' + drive - 1);
        read_folder(shell, root);
    }
    if (WinQueryWindowPos(shell->files_frame, &position) && position.cx > 0)
        WinSetWindowPos(shell->files_frame, HWND_TOP, 0, 0, 0, 0, SWP_SHOW | SWP_ZORDER | SWP_ACTIVATE);
    else
        WinSetWindowPos(shell->files_frame, HWND_TOP, 28, 44, shell->width - 56, shell->height - 96,
                       SWP_MOVE | SWP_SIZE | SWP_SHOW | SWP_ZORDER | SWP_ACTIVATE);
    WinSetFocus(HWND_DESKTOP, shell->files);
    WinInvalidateRect(shell->files, NULL, FALSE);
}

BOOL files_create(Shell *shell)
{
    ULONG flags = FCF_TITLEBAR | FCF_SYSMENU | FCF_SIZEBORDER;
    if (!WinRegisterClass(shell->anchor, FILES_CLASS, files_proc, 0, sizeof(PVOID)))
        return FALSE;
    shell->files_frame = WinCreateStdWindow(HWND_DESKTOP, 0, &flags, FILES_CLASS, "InvarWarp Files",
                                          0, NULLHANDLE, 0, &shell->files);
    if (!shell->files_frame || !shell->files)
        return FALSE;
    WinSetWindowPtr(shell->files, 0, shell);
    theme_font(shell->files);
    return TRUE;
}
