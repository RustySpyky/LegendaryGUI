#define UNICODE
#define _UNICODE
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <dwmapi.h>
#include <uxtheme.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shell32.lib")

#define IDC_EXE 1001
#define IDC_BASE 1002
#define IDC_SEARCH 1003
#define IDC_INSTALLED_ONLY 1004
#define IDC_LIST 1005
#define IDC_STATUS 1006
#define IDC_REFRESH 1101
#define IDC_AUTH 1102
#define IDC_INSTALL 1103
#define IDC_LAUNCH 1104
#define IDC_UPDATE 1105
#define IDC_UNINSTALL 1106
#define IDC_FOLDER 1107
#define IDC_BROWSE 1108
#define IDC_SHORTCUT 1109
#define IDC_THEME 1110
#define IDC_OVERRIDE_BASE 1111
#define IDC_ACHIEVEMENTS_ONLY 1112
#define IDC_DOWNLOAD_LEGENDARY 1113
#define IDC_EOS 1114
#define IDC_PRIMARY 1115
#define IDC_GAME_MENU 1116
#define IDC_TOOLS_MENU 1117
#define IDC_THEME_AUTO 1221
#define IDC_THEME_LIGHT 1222
#define IDC_THEME_DARK 1223
#define IDC_SELF_UPDATE 1224
#define IDC_SHEET_CLOSE 1230
#define IDT_LONG_PRESS 1231
#define IDC_WIN_MIN 1232
#define IDC_WIN_MAX 1233
#define IDC_WIN_CLOSE 1234
#define LGUI_VERSION L"1.6.0"
/* Modern is a Downloader-only third variant: touch-first pill rows and a
   long-press bottom sheet for the ROG Ally. There is deliberately no
   offline Modern; WITH_MODERN implies WITH_DOWNLOADER. */
#ifdef WITH_MODERN
#ifndef WITH_DOWNLOADER
#define WITH_DOWNLOADER
#endif
#define LGUI_VARIANT_NAME L"Modern"
#define LGUI_SELF_ASSET "LegendaryGUI-Modern.exe"
#define LGUI_SELF_ASSET_W L"LegendaryGUI-Modern.exe"
#elif defined(WITH_DOWNLOADER)
#define LGUI_VARIANT_NAME L"Downloader"
#define LGUI_SELF_ASSET "LegendaryGUI-Downloader.exe"
#define LGUI_SELF_ASSET_W L"LegendaryGUI-Downloader.exe"
#else
#define LGUI_VARIANT_NAME L""
#define LGUI_SELF_ASSET "LegendaryGUI.exe"
#define LGUI_SELF_ASSET_W L"LegendaryGUI.exe"
#endif
#define IDC_VERIFY 1201
#define IDC_INFO 1202
#define IDC_MOVE 1203
#define IDC_IMPORT 1204
#define IDC_SYNC_SAVES 1205
#define IDC_SYNC_SAVES_UPLOAD 1207
#define IDC_SYNC_SAVES_DOWNLOAD 1208
#define IDC_FORCE_REFRESH 1206
#define IDC_EOS_INSTALL_UPDATE 1211
#define IDC_EOS_INFO 1212
#define IDC_EOS_REMOVE 1213
#define WM_APP_CONSOLE_DONE (WM_APP + 1)

typedef struct {
    wchar_t title[320];
    wchar_t app[160];
    wchar_t releaseDate[32];
    int releaseSort;
    BOOL installed;
    BOOL achievements;
    long long installSize;
} Game;

static HWND hExe, hBase, hSearch, hInstalledOnly, hAchievementsOnly, hOverrideBase, hList, hStatus, hPrimary, hRefresh, hHeader;
static int onboardState = 0; /*0 refresh 1 get legendary 2 log in*/
static void CreateShortcutForSelected(HWND hwnd);
#ifdef WITH_DOWNLOADER
static void DownloadLegendary(HWND hwnd);
static void SelfUpdate(HWND hwnd);
#endif
static BOOL overrideBaseState = TRUE;
static wchar_t customBase[MAX_PATH] = L""; /* preserved while unchecked */
static wchar_t selfDirGlobal[MAX_PATH] = L"";
static wchar_t legendaryBase[MAX_PATH] = L"";
static BOOL darkMode = FALSE;
static BOOL installedOnlyState = FALSE;
static BOOL achievementsOnlyState = FALSE;
static int themeOverride = 0; /*0 auto 1 light 2 dark*/
static COLORREF colBg, colSurface, colText, colMuted, colAccent, colBorder, colField;
static HBRUSH brushBg = NULL, brushSurface = NULL, brushField = NULL;
static HFONT fontUI = NULL, fontTitle = NULL;
#ifdef WITH_MODERN
#define MODERN_TITLE_H 40
static HFONT fontModernTitle = NULL, fontPill = NULL, fontModernLabel = NULL, fontModernField = NULL;
static HWND hSheet = NULL, hSheetTitle = NULL;
static HWND hWinMin = NULL, hWinMax = NULL, hWinClose = NULL;
static HWND modernHover = NULL;   /* button/checkbox under the mouse */
static HWND modernEditHover = NULL;
static LRESULT CALLBACK ModernEditProc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);
static LRESULT CALLBACK ModernButtonProc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);
static HWND sheetButtons[8];
static POINT longPressPoint = {0, 0};
static int longPressItem = -1;
static void ShowBottomSheet(HWND hwnd);
static void LayoutBottomSheet(HWND hwnd);
static void HideBottomSheet(void);
#endif
static int sortColumn = 0;
static BOOL sortAscending = TRUE;

static void DetectTheme(void) {
    DWORD value = 1, size = sizeof(value);
    HKEY key;
    darkMode = FALSE;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", 0, KEY_READ, &key) == ERROR_SUCCESS) {
        if (RegQueryValueExW(key, L"AppsUseLightTheme", NULL, NULL, (BYTE*)&value, &size) == ERROR_SUCCESS) darkMode = (value == 0);
        RegCloseKey(key);
    }
    if (themeOverride == 1) darkMode = FALSE;
    if (themeOverride == 2) darkMode = TRUE;
    if (darkMode) {
#ifdef WITH_MODERN
        colBg = RGB(17,19,27); colSurface = RGB(35,39,54); colText = RGB(244,246,251); colMuted = RGB(168,175,193); colAccent = RGB(245,183,49); colBorder = RGB(72,79,99); colField = RGB(35,39,54);
#else
        colBg = RGB(24,26,34); colSurface = RGB(36,39,50); colText = RGB(242,244,248); colMuted = RGB(170,176,190); colAccent = RGB(245,183,49); colBorder = RGB(64,69,84); colField = RGB(36,39,50);
#endif
    } else {
#ifdef WITH_MODERN
        colBg = RGB(236,239,246); colSurface = RGB(255,255,255); colText = RGB(26,29,39); colMuted = RGB(94,102,120); colAccent = RGB(196,124,0); colBorder = RGB(198,206,221); colField = RGB(255,255,255);
#else
        colBg = RGB(246,247,250); colSurface = RGB(255,255,255); colText = RGB(28,31,40); colMuted = RGB(96,103,120); colAccent = RGB(196,124,0); colBorder = RGB(214,218,228); colField = RGB(255,255,255);
#endif
    }
    if (brushBg) DeleteObject(brushBg);
    if (brushSurface) DeleteObject(brushSurface);
    if (brushField) DeleteObject(brushField);
    brushBg = CreateSolidBrush(colBg);
    brushSurface = CreateSolidBrush(colSurface);
    brushField = CreateSolidBrush(colField);
}

static Game *games = NULL;
static int gameCount = 0, gameCap = 0;

static void SetStatus(const wchar_t *s) { SetWindowTextW(hStatus, s); }

static void AddGame(const wchar_t *title, const wchar_t *app, BOOL installed) {
    for (int i = 0; i < gameCount; i++) {
        if (_wcsicmp(games[i].app, app) == 0) {
            if (installed) games[i].installed = TRUE;
            if (games[i].title[0] == 0 && title[0]) wcsncpy(games[i].title, title, 319);
            return;
        }
    }
    if (gameCount >= gameCap) {
        gameCap = gameCap ? gameCap * 2 : 256;
        games = (Game*)realloc(games, gameCap * sizeof(Game));
    }
    memset(&games[gameCount], 0, sizeof(Game));
    wcsncpy(games[gameCount].title, title[0] ? title : app, 319);
    wcsncpy(games[gameCount].app, app, 159);
    games[gameCount].installed = installed;
    gameCount++;
}

static int cmpGame(const void *a, const void *b) {
    const Game *ga = (const Game*)a, *gb = (const Game*)b;
    int result = 0;
    switch (sortColumn) {
    case 1: result = _wcsicmp(ga->app, gb->app); break;
    case 2: { /* Installed: size for installed games, -- otherwise.
                 Installed sort by size; uninstalled always last,
                 whichever direction. */
        int rankA = ga->installSize > 0 ? 0 : ga->installed ? 1 : 2;
        int rankB = gb->installSize > 0 ? 0 : gb->installed ? 1 : 2;
        if (rankA != rankB) return rankA - rankB;
        if (rankA == 0)
            result = (ga->installSize > gb->installSize) - (ga->installSize < gb->installSize);
        break;
    }
    case 3: result = (ga->achievements > gb->achievements) - (ga->achievements < gb->achievements); break;
    case 4:
        if (!ga->releaseSort && !gb->releaseSort) result = 0;
        else if (!ga->releaseSort) return 1; /* blank dates always last */
        else if (!gb->releaseSort) return -1;
        else result = (ga->releaseSort > gb->releaseSort) - (ga->releaseSort < gb->releaseSort);
        break;
    default: result = _wcsicmp(ga->title, gb->title); break;
    }
    if (result == 0) result = _wcsicmp(ga->title, gb->title);
    return sortAscending ? result : -result;
}

static void SortGames(void) {
    if (gameCount > 1) qsort(games, gameCount, sizeof(Game), cmpGame);
}

static wchar_t *Utf8ToWide(const char *s, DWORD len) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s, (int)len, NULL, 0);
    if (n <= 0) {
        n = MultiByteToWideChar(CP_ACP, 0, s, (int)len, NULL, 0);
        wchar_t *w = (wchar_t*)calloc(n + 1, sizeof(wchar_t));
        MultiByteToWideChar(CP_ACP, 0, s, (int)len, w, n);
        return w;
    }
    wchar_t *w = (wchar_t*)calloc(n + 1, sizeof(wchar_t));
    MultiByteToWideChar(CP_UTF8, 0, s, (int)len, w, n);
    return w;
}

static void QuoteArg(wchar_t *dst, size_t cap, const wchar_t *s) {
    if (wcschr(s, L' ') || wcschr(s, L'"')) {
        wcsncat(dst, L"\"", cap - wcslen(dst) - 1);
        wcsncat(dst, s, cap - wcslen(dst) - 1);
        wcsncat(dst, L"\"", cap - wcslen(dst) - 1);
    } else {
        wcsncat(dst, s, cap - wcslen(dst) - 1);
    }
}

static wchar_t *CaptureLegendary(const wchar_t *args) {
    wchar_t exe[MAX_PATH], cmd[4096] = L"";
    GetWindowTextW(hExe, exe, MAX_PATH);
    QuoteArg(cmd, 4096, exe);
    wcsncat(cmd, L" ", 4095 - wcslen(cmd));
    wcsncat(cmd, args, 4095 - wcslen(cmd));

    SECURITY_ATTRIBUTES sa = { sizeof(sa), NULL, TRUE };
    HANDLE readPipe, writePipe;
    if (!CreatePipe(&readPipe, &writePipe, &sa, 0)) return NULL;
    SetHandleInformation(readPipe, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW si; PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si)); ZeroMemory(&pi, sizeof(pi));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdOutput = writePipe;
    si.hStdError = writePipe;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

    wchar_t workdir[MAX_PATH]; wcsncpy(workdir, exe, MAX_PATH - 1); workdir[MAX_PATH-1]=0;
    wchar_t *slash = wcsrchr(workdir, L'\\'); if (slash) *slash = 0;

    BOOL ok = CreateProcessW(NULL, cmd, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, workdir[0] ? workdir : NULL, &si, &pi);
    CloseHandle(writePipe);
    if (!ok) { CloseHandle(readPipe); return NULL; }

    size_t cap = 1 << 16, len = 0;
    char *buf = (char*)malloc(cap);
    DWORD got;
    while (ReadFile(readPipe, buf + len, (DWORD)(cap - len - 1), &got, NULL) && got > 0) {
        len += got;
        if (cap - len < 8192) { cap *= 2; buf = (char*)realloc(buf, cap); }
    }
    buf[len] = 0;
    CloseHandle(readPipe);
    WaitForSingleObject(pi.hProcess, INFINITE);
    CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
    wchar_t *wide = Utf8ToWide(buf, (DWORD)len);
    free(buf);
    return wide;
}

static void ParseLegendaryList(wchar_t *text, BOOL installed) {
    if (!text) return;
    wchar_t *save = NULL;
    wchar_t *line = wcstok_s(text, L"\r\n", &save);
    while (line) {
        wchar_t *star = wcsstr(line, L"* ");
        if (star) {
            wchar_t *titleStart = star + 2;
            wchar_t *paren = wcsstr(titleStart, L" (");
            if (paren) {
                wchar_t title[320] = L"", app[160] = L"";
                size_t tlen = (size_t)(paren - titleStart);
                if (tlen > 319) tlen = 319;
                wcsncpy(title, titleStart, tlen);
                wchar_t *appStart = paren + 2;
                while (*appStart == L' ' || *appStart == L'\t') appStart++;
                if (_wcsnicmp(appStart, L"App name:", 9) == 0) {
                    appStart += 9;
                    while (*appStart == L' ' || *appStart == L'\t') appStart++;
                }
                wchar_t *end = appStart;
                while (*end && *end != L'|' && *end != L')') end++;
                size_t alen = (size_t)(end - appStart);
                while (alen > 0 && (appStart[alen-1] == L' ' || appStart[alen-1] == L'\t')) alen--;
                if (alen > 159) alen = 159;
                wcsncpy(app, appStart, alen);
                if (app[0]) AddGame(title, app, installed);
            }
        }
        line = wcstok_s(NULL, L"\r\n", &save);
    }
}

static BOOL ContainsNoCase(const wchar_t *hay, const wchar_t *needle) {
    if (!needle[0]) return TRUE;
    size_t hlen = wcslen(hay), nlen = wcslen(needle);
    if (nlen > hlen) return FALSE;
    for (size_t i = 0; i + nlen <= hlen; i++) {
        if (_wcsnicmp(hay + i, needle, nlen) == 0) return TRUE;
    }
    return FALSE;
}


static BOOL ExtractDateAt(const char *pos, const char *key, Game *game) {
    if (!pos) return FALSE;
    const char *colon = strchr(pos + strlen(key), ':');
    if (!colon) return FALSE;
    const char *p = colon + 1;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    if (*p != '"') return FALSE;
    p++;
    /* Expect YYYY-MM-DD, optionally followed by a time. Anything else: ignore. */
    if (!(p[0] >= '0' && p[0] <= '9' && p[1] >= '0' && p[1] <= '9' &&
          p[2] >= '0' && p[2] <= '9' && p[3] >= '0' && p[3] <= '9' && p[4] == '-' &&
          p[5] >= '0' && p[5] <= '9' && p[6] >= '0' && p[6] <= '9' && p[7] == '-' &&
          p[8] >= '0' && p[8] <= '9' && p[9] >= '0' && p[9] <= '9')) return FALSE;
    int year = atoi(p), month = atoi(p + 5), day = atoi(p + 8);
    if (year < 1970 || year > 2100 || month < 1 || month > 12 || day < 1 || day > 31) return FALSE;
    int sort = year * 10000 + month * 100 + day;
    if (game->releaseSort && game->releaseSort <= sort) return TRUE; /* keep earliest */
    _snwprintf(game->releaseDate, 31, L"%04d-%02d-%02d", year, month, day);
    game->releaseSort = sort;
    return TRUE;
}

/* Legendary's metadata cache is the Epic catalog item (bulk/items), which
   has NO pcReleaseDate/releaseDate/effectiveDate -- those live on the store
   offer, which Legendary never caches (verified: Achievements column works
   from the same files, date column was all dashes). What the catalog item
   does have: releaseInfo[].dateAdded (when the release was added on Epic)
   and creationDate (catalog item creation). Column is labelled
   "Epic listed" accordingly -- not the game's original release date. */
static void ExtractEpicListedDate(const char *buf, Game *game) {
    const char *pos = buf;
    BOOL found = FALSE;
    while ((pos = strstr(pos, "\"dateAdded\"")) != NULL) {
        if (ExtractDateAt(pos, "\"dateAdded\"", game)) found = TRUE;
        pos += 11;
    }
    if (!found) ExtractDateAt(strstr(buf, "\"creationDate\""), "\"creationDate\"", game);
}

static void LegendaryConfigDir(wchar_t *configDir, size_t cap) {
    configDir[0] = 0;
    if (GetEnvironmentVariableW(L"LEGENDARY_CONFIG_PATH", configDir, (DWORD)cap) && configDir[0]) return;
    wchar_t xdg[MAX_PATH] = L"";
    if (GetEnvironmentVariableW(L"XDG_CONFIG_HOME", xdg, MAX_PATH) && xdg[0]) {
        _snwprintf(configDir, cap - 1, L"%s\\legendary", xdg);
        return;
    }
    wchar_t home[MAX_PATH] = L"";
    GetEnvironmentVariableW(L"USERPROFILE", home, MAX_PATH);
    _snwprintf(configDir, cap - 1, L"%s\\.config\\legendary", home);
}

/* Installed size from Legendary's local installed.json (install_size,
   bytes). Download size for uninstalled games is NOT cached anywhere:
   it needs each game's manifest (legendary info/install analysis), i.e.
   per-game network/CLI work for hundreds of games. Installed column
   therefore shows size for installed games, -- otherwise -- no fake
   download sizes,
   no slow refresh, no folder scanning. */
static void ScanInstalledSizes(void) {
    wchar_t configDir[MAX_PATH], path[MAX_PATH];
    LegendaryConfigDir(configDir, MAX_PATH);
    _snwprintf(path, MAX_PATH - 1, L"%s\\installed.json", configDir);
    FILE *f = _wfopen(path, L"rb");
    if (!f) return;
    fseek(f, 0, SEEK_END); long size = ftell(f); fseek(f, 0, SEEK_SET);
    if (size <= 0 || size > 16 * 1024 * 1024) { fclose(f); return; }
    char *buf = malloc(size + 1);
    if (!buf) { fclose(f); return; }
    size_t read = fread(buf, 1, size, f); buf[read] = 0; fclose(f);
    const char *pos = buf;
    while ((pos = strstr(pos, "\"app_name\"")) != NULL) {
        const char *colon = strchr(pos, ':');
        if (!colon) break;
        const char *q1 = strchr(colon, '"');
        if (!q1) break;
        const char *q2 = strchr(q1 + 1, '"');
        if (!q2) break;
        char app[160]; size_t n = (size_t)(q2 - q1 - 1);
        if (n > 159) n = 159;
        memcpy(app, q1 + 1, n); app[n] = 0;
        const char *nextApp = strstr(q2, "\"app_name\"");
        const char *sz = strstr(q2, "\"install_size\"");
        if (sz && (!nextApp || sz < nextApp)) {
            const char *sc = strchr(sz, ':');
            if (sc) {
                long long bytes = strtoll(sc + 1, NULL, 10);
                wchar_t wapp[160];
                MultiByteToWideChar(CP_UTF8, 0, app, -1, wapp, 160);
                for (int i = 0; i < gameCount; i++)
                    if (_wcsicmp(games[i].app, wapp) == 0) games[i].installSize = bytes;
            }
        }
        pos = q2;
    }
    free(buf);
}

static void ScanMetadata(void) {
    wchar_t configDir[MAX_PATH];
    LegendaryConfigDir(configDir, MAX_PATH);
    wchar_t pattern[MAX_PATH];
    _snwprintf(pattern, MAX_PATH - 1, L"%s\\metadata\\*.json", configDir);
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pattern, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        wchar_t app[160]; wcsncpy(app, fd.cFileName, 159); app[159] = 0;
        wchar_t *dot = wcsrchr(app, L'.'); if (dot) *dot = 0;
        int idx = -1;
        for (int i = 0; i < gameCount; i++) if (_wcsicmp(games[i].app, app) == 0) { idx = i; break; }
        if (idx < 0) continue;
        wchar_t path[MAX_PATH];
        _snwprintf(path, MAX_PATH - 1, L"%s\\metadata\\%s", configDir, fd.cFileName);
        FILE *f = _wfopen(path, L"rb");
        if (!f) continue;
        fseek(f, 0, SEEK_END); long size = ftell(f); fseek(f, 0, SEEK_SET);
        if (size <= 0 || size > 16 * 1024 * 1024) { fclose(f); continue; }
        char *buf = malloc(size + 1);
        if (!buf) { fclose(f); continue; }
        size_t read = fread(buf, 1, size, f); buf[read] = 0; fclose(f);
        char *pos = strstr(buf, "\"total_achievements\"");
        if (pos) {
            char *colon = strchr(pos, ':');
            if (colon && atoi(colon + 1) > 0) games[idx].achievements = TRUE;
        }
        ExtractEpicListedDate(buf, &games[idx]);
        free(buf);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

static Game *SelectedGame(void);
static void UpdatePrimaryButton(void) {
    if (!hPrimary) return;
    Game *g = SelectedGame();
    SetWindowTextW(hPrimary, g && g->installed ? L"Launch" : L"Install");
    EnableWindow(hPrimary, g != NULL);
    InvalidateRect(hPrimary, NULL, TRUE);
}

static void RenderList(void) {
    wchar_t query[256]; GetWindowTextW(hSearch, query, 256);
    BOOL installedOnly = installedOnlyState;
    ListView_DeleteAllItems(hList);
    int shown = 0, installedCount = 0, achievementCount = 0;
    for (int i = 0; i < gameCount; i++) {
        if (games[i].installed) installedCount++;
        if (games[i].achievements) achievementCount++;
        if (installedOnly && !games[i].installed) continue;
        if (achievementsOnlyState && !games[i].achievements) continue;
        if (!ContainsNoCase(games[i].title, query) && !ContainsNoCase(games[i].app, query)) continue;
        LVITEMW item; ZeroMemory(&item, sizeof(item));
        item.mask = LVIF_TEXT | LVIF_PARAM;
        item.iItem = shown;
        item.pszText = games[i].title;
        item.lParam = i;
        ListView_InsertItem(hList, &item);
        ListView_SetItemText(hList, shown, 1, games[i].app);
        wchar_t installedText[32] = L"—";
        if (games[i].installSize > 0) {
            double gib = games[i].installSize / (1024.0 * 1024.0 * 1024.0);
            if (gib >= 1.0) _snwprintf(installedText, 31, L"%.2f GiB", gib);
            else _snwprintf(installedText, 31, L"%.0f MiB", games[i].installSize / (1024.0 * 1024.0));
        } else if (games[i].installed) {
            wcsncpy(installedText, L"Yes", 31); /* installed, size unknown */
        }
        ListView_SetItemText(hList, shown, 2, installedText);
        ListView_SetItemText(hList, shown, 3, games[i].achievements ? L"Yes" : L"");
        ListView_SetItemText(hList, shown, 4, games[i].releaseDate[0] ? games[i].releaseDate : L"—");
        shown++;
    }
    wchar_t status[256];
    _snwprintf(status, 255, L"%d shown / %d games / %d installed / %d with achievements", shown, gameCount, installedCount, achievementCount);
    SetStatus(status);
    UpdatePrimaryButton();
}

static BOOL LegendaryExeExists(void) {
    wchar_t exe[MAX_PATH];
    if (!hExe) return FALSE;
    GetWindowTextW(hExe, exe, MAX_PATH);
    if (!exe[0]) return FALSE;
    DWORD attr = GetFileAttributesW(exe);
    return attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY);
}

/* Main button is the next step: Get Legendary -> Log in -> Refresh library.
   Detection is local only (exe existence + last refresh result); no
   startup network or login probing. */
static void UpdateOnboarding(void) {
    if (!hRefresh) return;
    if (!LegendaryExeExists()) onboardState = 1;
    else if (onboardState == 1) onboardState = 0;
    SetWindowTextW(hRefresh, onboardState == 1 ? L"Get Legendary" :
                             onboardState == 2 ? L"Log in" : L"Refresh library");
    InvalidateRect(hRefresh, NULL, TRUE);
    if (onboardState == 1)
        SetStatus(L"Legendary not found. Click Get Legendary to set it up.");
    else if (onboardState == 2)
        SetStatus(L"Legendary is not logged in. Click Log in, finish auth in the console, and the library will refresh.");
}

static void RefreshLibrary(HWND hwnd) {
    if (!LegendaryExeExists()) { onboardState = 1; UpdateOnboarding(); return; }
    SetStatus(L"Loading games from Legendary...");
    UpdateWindow(hStatus);
    gameCount = 0;
    wchar_t *installed = CaptureLegendary(L"list-installed");
    ParseLegendaryList(installed, TRUE);
    free(installed);
    wchar_t *library = CaptureLegendary(L"list-games");
    /* legendary list-games prints "[cli] ERROR: Login failed, cannot
       continue!" and exits 1 when not logged in (cli.py list_games). */
    BOOL authFailed = library && (ContainsNoCase(library, L"Login failed") ||
                                  ContainsNoCase(library, L"No saved credentials") ||
                                  ContainsNoCase(library, L"not logged in"));
    ParseLegendaryList(library, FALSE);
    free(library);
    ScanMetadata();
    ScanInstalledSizes();
    SortGames();
    RenderList();
    if (authFailed && gameCount == 0) {
        onboardState = 2;
        UpdateOnboarding();
    } else if (gameCount > 0) {
        onboardState = 0;
        UpdateOnboarding();
        RenderList(); /* restore counts status overwritten by onboarding */
    } else {
        onboardState = 0;
        UpdateOnboarding();
        MessageBoxW(hwnd, L"No games parsed. Check the legendary.exe path, then use Tools > Login / Auth and Refresh again.", L"Legendary GUI", MB_OK | MB_ICONWARNING);
    }
}

static Game *SelectedGame(void) {
    int sel = ListView_GetNextItem(hList, -1, LVNI_SELECTED);
    if (sel < 0) return NULL;
    LVITEMW item; ZeroMemory(&item, sizeof(item));
    item.mask = LVIF_PARAM; item.iItem = sel;
    ListView_GetItem(hList, &item);
    if (item.lParam < 0 || item.lParam >= gameCount) return NULL;
    return &games[item.lParam];
}

typedef struct {
    HWND hwnd;
    HANDLE process;
    wchar_t title[512];
    BOOL refreshAfter;
} ConsoleWait;

static DWORD WINAPI ConsoleWaitThread(void *param) {
    ConsoleWait *wait = (ConsoleWait*)param;
    WaitForSingleObject(wait->process, INFINITE);
    DWORD exitCode = 0;
    GetExitCodeProcess(wait->process, &exitCode);
    CloseHandle(wait->process);
    if (!PostMessageW(wait->hwnd, WM_APP_CONSOLE_DONE, (WPARAM)exitCode, (LPARAM)wait)) free(wait);
    return 0;
}

/* command is a full command line (already quoted) to run in a visible console.
   pauseAlways keeps output readable (info/auth/launch); otherwise the console
   pauses only on failure so auto-refresh actions close cleanly on success. */
static void RunConsoleCommand(HWND hwnd, const wchar_t *title, const wchar_t *command, BOOL refreshAfter, BOOL pauseAlways) {
    wchar_t safeTitle[512];
    wcsncpy(safeTitle, title, 511); safeTitle[511] = 0;
    for (wchar_t *p = safeTitle; *p; p++) if (wcschr(L"&|<>^%\"", *p)) *p = L'-';
    wchar_t cmd[16384] = L"cmd.exe /c title ";
    wcsncat(cmd, safeTitle, 16383 - wcslen(cmd));
    wcsncat(cmd, L" & ", 16383 - wcslen(cmd));
    wcsncat(cmd, command, 16383 - wcslen(cmd));
    /* cmd expands %VAR% when the whole /c line is parsed, before anything
       runs, so %ERRORLEVEL%/%LEGENDARYGUI_EC% here would be stale/literal
       (v1.3.1 bug: every action reported failure). set /a evaluates
       ERRORLEVEL at execution time; delayed expansion is enabled only
       after the real command has run, so ! in game titles/paths in that
       command is never mangled. */
    wcsncat(cmd, L" & set /a LEGENDARYGUI_EC=ERRORLEVEL & setlocal EnableDelayedExpansion", 16383 - wcslen(cmd));
    if (pauseAlways) {
        wcsncat(cmd, L" & echo. & echo Done. Press any key to close. & pause >nul", 16383 - wcslen(cmd));
    } else {
        wcsncat(cmd, L" & if not \"!LEGENDARYGUI_EC!\"==\"0\" (echo. & echo Failed with exit code !LEGENDARYGUI_EC!. Press any key to close. & pause >nul)", 16383 - wcslen(cmd));
    }
    wcsncat(cmd, L" & exit /b !LEGENDARYGUI_EC!", 16383 - wcslen(cmd));

    STARTUPINFOW si; PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si)); ZeroMemory(&pi, sizeof(pi));
    si.cb = sizeof(si);
    if (!CreateProcessW(NULL, cmd, NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi)) {
        MessageBoxW(hwnd, L"Could not start cmd.exe console.", L"Legendary GUI", MB_OK | MB_ICONERROR);
        return;
    }
    CloseHandle(pi.hThread);
    ConsoleWait *wait = (ConsoleWait*)calloc(1, sizeof(ConsoleWait));
    if (!wait) { CloseHandle(pi.hProcess); return; }
    wait->hwnd = hwnd;
    wait->process = pi.hProcess;
    wait->refreshAfter = refreshAfter;
    wcsncpy(wait->title, title, 511);
    HANDLE thread = CreateThread(NULL, 0, ConsoleWaitThread, wait, 0, NULL);
    if (thread) CloseHandle(thread);
    else { CloseHandle(pi.hProcess); free(wait); }
    wchar_t status[600];
    _snwprintf(status, 599, L"Running: %s", title);
    SetStatus(status);
}

static void RunConsole(HWND hwnd, const wchar_t *title, const wchar_t *args, BOOL refreshAfter, BOOL pauseAlways) {
    wchar_t exe[MAX_PATH], command[8192] = L"";
    GetWindowTextW(hExe, exe, MAX_PATH);
    QuoteArg(command, 8192, exe);
    wcsncat(command, L" ", 8191 - wcslen(command));
    wcsncat(command, args, 8191 - wcslen(command));
    RunConsoleCommand(hwnd, title, command, refreshAfter, pauseAlways);
}


static void TrimWide(wchar_t *s) {
    wchar_t *start = s;
    while (*start == L' ' || *start == L'\t' || *start == L'\r' || *start == L'\n') start++;
    if (start != s) memmove(s, start, (wcslen(start) + 1) * sizeof(wchar_t));
    size_t n = wcslen(s);
    while (n && (s[n-1] == L' ' || s[n-1] == L'\t' || s[n-1] == L'\r' || s[n-1] == L'\n' || s[n-1] == L'"')) s[--n] = 0;
    if (s[0] == L'"') memmove(s, s + 1, (wcslen(s)) * sizeof(wchar_t));
}

static void ExpandHome(wchar_t *path, size_t cap) {
    wchar_t expanded[MAX_PATH];
    if (path[0] == L'~' && (path[1] == L'\\' || path[1] == L'/' || path[1] == 0)) {
        wchar_t home[MAX_PATH] = L"";
        GetEnvironmentVariableW(L"USERPROFILE", home, MAX_PATH);
        _snwprintf(expanded, MAX_PATH - 1, L"%s%s", home, path + 1);
        wcsncpy(path, expanded, cap - 1); path[cap-1] = 0;
    }
    ExpandEnvironmentStringsW(path, expanded, MAX_PATH);
    wcsncpy(path, expanded, cap - 1); path[cap-1] = 0;
    for (wchar_t *q = path; *q; q++) if (*q == L'/') *q = L'\\';
}

static void LoadLegendaryBase(void) {
    wchar_t home[MAX_PATH] = L"";
    GetEnvironmentVariableW(L"USERPROFILE", home, MAX_PATH);
    _snwprintf(legendaryBase, MAX_PATH - 1, L"%s\\Games", home);
    wchar_t config[MAX_PATH];
    _snwprintf(config, MAX_PATH - 1, L"%s\\.config\\legendary\\config.ini", home);
    FILE *f = _wfopen(config, L"r, ccs=UTF-8");
    if (!f) return;
    wchar_t line[1024];
    while (fgetws(line, 1024, f)) {
        wchar_t *p = line;
        while (*p == L' ' || *p == L'\t') p++;
        if (_wcsnicmp(p, L"install_dir", 11) != 0) continue;
        wchar_t *eq = wcschr(p, L'=');
        if (!eq) continue;
        wchar_t value[MAX_PATH];
        wcsncpy(value, eq + 1, MAX_PATH - 1); value[MAX_PATH-1] = 0;
        wchar_t *comment = wcschr(value, L';');
        if (comment) *comment = 0;
        TrimWide(value);
        if (value[0]) {
            wcsncpy(legendaryBase, value, MAX_PATH - 1);
            ExpandHome(legendaryBase, MAX_PATH);
        }
        break;
    }
    fclose(f);
}

static void EffectiveBase(wchar_t *base, size_t cap) {
    if (overrideBaseState) {
        GetWindowTextW(hBase, base, (int)cap);
        if (!base[0]) wcsncpy(base, selfDirGlobal, cap - 1);
    } else {
        wcsncpy(base, legendaryBase, cap - 1);
    }
    base[cap-1] = 0;
}

static BOOL PickFolder(HWND hwnd, const wchar_t *title, wchar_t *out, size_t cap) {
    BROWSEINFOW bi; ZeroMemory(&bi, sizeof(bi));
    bi.hwndOwner = hwnd;
    bi.lpszTitle = title;
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    LPITEMIDLIST pidl = SHBrowseForFolderW(&bi);
    BOOL ok = FALSE;
    if (pidl) {
        ok = SHGetPathFromIDListW(pidl, out) && out[0];
        CoTaskMemFree(pidl);
    }
    CoUninitialize();
    (void)cap;
    return ok;
}

static void RunForSelected(HWND hwnd, int action) {
    Game *g = SelectedGame();
    if (!g) { MessageBoxW(hwnd, L"Select a game first.", L"Legendary GUI", MB_OK); return; }
    wchar_t base[MAX_PATH], args[4096] = L"", title[512] = L"";
    EffectiveBase(base, MAX_PATH);
    if (action == IDC_INSTALL || action == IDC_UPDATE) {
        if (overrideBaseState) CreateDirectoryW(base, NULL);
        wcsncpy(args, L"-y install ", 4095);
        QuoteArg(args, 4096, g->app);
        if (overrideBaseState) {
            wcsncat(args, L" --base-path ", 4095 - wcslen(args));
            QuoteArg(args, 4096, base);
        }
        wcsncat(args, L" --skip-sdl", 4095 - wcslen(args));
        _snwprintf(title, 511, L"%s %s", action == IDC_INSTALL ? L"Install" : L"Update", g->title);
    } else if (action == IDC_LAUNCH) {
        wcsncpy(args, L"launch ", 4095);
        QuoteArg(args, 4096, g->app);
        _snwprintf(title, 511, L"Launch %s", g->title);
    } else if (action == IDC_UNINSTALL) {
        wchar_t msg[640];
        _snwprintf(msg, 639, L"Uninstall %s (%s)?\n\nThis deletes the installed game files.", g->title, g->app);
        if (MessageBoxW(hwnd, msg, L"Confirm uninstall", MB_YESNO | MB_ICONWARNING) != IDYES) return;
        wcsncpy(args, L"-y uninstall ", 4095);
        QuoteArg(args, 4096, g->app);
        _snwprintf(title, 511, L"Uninstall %s", g->title);
    } else if (action == IDC_VERIFY) {
        wcsncpy(args, L"verify ", 4095);
        QuoteArg(args, 4096, g->app);
        _snwprintf(title, 511, L"Verify %s", g->title);
    } else if (action == IDC_INFO) {
        wcsncpy(args, L"info ", 4095);
        QuoteArg(args, 4096, g->app);
        _snwprintf(title, 511, L"Info %s", g->title);
    } else if (action == IDC_SYNC_SAVES || action == IDC_SYNC_SAVES_UPLOAD || action == IDC_SYNC_SAVES_DOWNLOAD) {
        /* Saves are precious: confirm direction + consequence, default No. */
        const wchar_t *dir = action == IDC_SYNC_SAVES_UPLOAD ? L"Upload only" :
                             action == IDC_SYNC_SAVES_DOWNLOAD ? L"Download only" : L"Sync saves (bidirectional)";
        const wchar_t *consequence = action == IDC_SYNC_SAVES_UPLOAD ?
            L"Your local save will be uploaded and will overwrite the cloud save if it is newer." :
            action == IDC_SYNC_SAVES_DOWNLOAD ?
            L"The cloud save will be downloaded and will overwrite your local save if it is newer." :
            L"The newer save wins: this may overwrite your local save with the cloud save, or the cloud save with your local save.";
        wchar_t msg[1024];
        _snwprintf(msg, 1023, L"%s for %s (%s)?\n\n%s\n\nAre you sure?", dir, g->title, g->app, consequence);
        if (MessageBoxW(hwnd, msg, L"Confirm save sync", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return;
        /* legendary usage: sync-saves [--skip-upload] [--skip-download] [<App Name>] */
        wcsncpy(args, action == IDC_SYNC_SAVES_UPLOAD ? L"sync-saves --skip-download " :
                      action == IDC_SYNC_SAVES_DOWNLOAD ? L"sync-saves --skip-upload " : L"sync-saves ", 4095);
        QuoteArg(args, 4096, g->app);
        _snwprintf(title, 511, L"%s %s", dir, g->title);
    } else if (action == IDC_MOVE) {
        wchar_t dest[MAX_PATH] = L"";
        if (!PickFolder(hwnd, L"Choose the new base folder to move this game into", dest, MAX_PATH)) return;
        wcsncpy(args, L"move ", 4095);
        QuoteArg(args, 4096, g->app);
        wcsncat(args, L" ", 4095 - wcslen(args));
        QuoteArg(args, 4096, dest);
        _snwprintf(title, 511, L"Move %s", g->title);
    } else if (action == IDC_IMPORT) {
        wchar_t dir[MAX_PATH] = L"";
        if (!PickFolder(hwnd, L"Choose the folder where this game is already installed", dir, MAX_PATH)) return;
        wcsncpy(args, L"import ", 4095);
        QuoteArg(args, 4096, g->app);
        wcsncat(args, L" ", 4095 - wcslen(args));
        QuoteArg(args, 4096, dir);
        _snwprintf(title, 511, L"Import %s", g->title);
    } else {
        return;
    }
    BOOL refreshAfter = (action == IDC_INSTALL || action == IDC_UPDATE ||
                         action == IDC_UNINSTALL || action == IDC_MOVE || action == IDC_IMPORT);
    BOOL pauseAlways = !refreshAfter; /* launch/verify/info/sync output stays readable */
    RunConsole(hwnd, title, args, refreshAfter, pauseAlways);
}

static void RunEosAction(HWND hwnd, int action) {
    wchar_t exe[MAX_PATH];
    GetWindowTextW(hExe, exe, MAX_PATH);
    if (action == IDC_EOS_INSTALL_UPDATE) {
        /* update if installed, install otherwise */
        wchar_t command[8192] = L"";
        QuoteArg(command, 8192, exe);
        wcsncat(command, L" eos-overlay update || ", 8191 - wcslen(command));
        QuoteArg(command, 8192, exe);
        wcsncat(command, L" eos-overlay install", 8191 - wcslen(command));
        RunConsoleCommand(hwnd, L"EOS Overlay install/update", command, TRUE, FALSE);
    } else if (action == IDC_EOS_INFO) {
        RunConsole(hwnd, L"EOS Overlay info", L"eos-overlay info", FALSE, TRUE);
    } else if (action == IDC_EOS_REMOVE) {
        if (MessageBoxW(hwnd, L"Remove the EOS Overlay?", L"Confirm EOS Overlay removal",
                        MB_YESNO | MB_ICONWARNING) != IDYES) return;
        RunConsole(hwnd, L"EOS Overlay remove", L"eos-overlay remove", TRUE, FALSE);
    }
}

static void ApplyTheme(HWND hwnd, int override) {
    themeOverride = override;
    DetectTheme();
    BOOL useDark = darkMode;
    DwmSetWindowAttribute(hwnd, 20, &useDark, sizeof(useDark));
    SetWindowTheme(hList, darkMode ? L"DarkMode_Explorer" : L"Explorer", NULL);
    hHeader = ListView_GetHeader(hList);
    if (hHeader) { SetWindowTheme(hHeader, L"", L""); InvalidateRect(hHeader, NULL, TRUE); }
#ifdef WITH_MODERN
    ListView_SetBkColor(hList, colBg);
    ListView_SetTextBkColor(hList, colBg);
#else
    ListView_SetBkColor(hList, colSurface);
    ListView_SetTextBkColor(hList, colSurface);
#endif
    ListView_SetTextColor(hList, colText);
#ifdef WITH_MODERN
    /* Child frames (rounded edit outlines) repaint too, not just client. */
    RedrawWindow(hwnd, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_FRAME);
#else
    InvalidateRect(hwnd, NULL, TRUE);
#endif
}

static void AppendSyncSavesMenu(HMENU menu, BOOL enabled) {
    HMENU sub = CreatePopupMenu();
    UINT flags = enabled ? MF_STRING : (MF_STRING | MF_GRAYED);
    AppendMenuW(sub, flags, IDC_SYNC_SAVES, L"Sync saves (bidirectional)...");
    AppendMenuW(sub, flags, IDC_SYNC_SAVES_UPLOAD, L"Upload only...");
    AppendMenuW(sub, flags, IDC_SYNC_SAVES_DOWNLOAD, L"Download only...");
    AppendMenuW(menu, MF_POPUP | (enabled ? 0 : MF_GRAYED), (UINT_PTR)sub, L"Sync saves");
}

static void BuildGameMenu(HMENU menu) {
    Game *g = SelectedGame();
    UINT dis = MF_STRING | MF_GRAYED;
    if (!g) {
        AppendMenuW(menu, dis, IDC_INSTALL, L"Install / Launch");
        AppendMenuW(menu, dis, IDC_UPDATE, L"Update / Repair");
        AppendMenuW(menu, dis, IDC_VERIFY, L"Verify files");
        AppendMenuW(menu, dis, IDC_INFO, L"Info");
        AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
        AppendMenuW(menu, dis, IDC_MOVE, L"Move...");
        AppendMenuW(menu, dis, IDC_IMPORT, L"Import existing install...");
        AppendSyncSavesMenu(menu, FALSE);
        AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
        AppendMenuW(menu, MF_STRING, IDC_FORCE_REFRESH, L"Force refresh metadata");
        AppendMenuW(menu, dis, IDC_SHORTCUT, L"Create desktop shortcut");
        AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
        AppendMenuW(menu, dis, IDC_UNINSTALL, L"Uninstall...");
        return;
    }
    AppendMenuW(menu, MF_STRING, g->installed ? IDC_LAUNCH : IDC_INSTALL,
                g->installed ? L"Launch" : L"Install");
    AppendMenuW(menu, g->installed ? MF_STRING : dis, IDC_UPDATE, L"Update / Repair");
    AppendMenuW(menu, g->installed ? MF_STRING : dis, IDC_VERIFY, L"Verify files");
    AppendMenuW(menu, MF_STRING, IDC_INFO, L"Info");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, g->installed ? MF_STRING : dis, IDC_MOVE, L"Move...");
    AppendMenuW(menu, g->installed ? dis : MF_STRING, IDC_IMPORT, L"Import existing install...");
    AppendSyncSavesMenu(menu, g->installed);
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, IDC_FORCE_REFRESH, L"Force refresh metadata");
    AppendMenuW(menu, MF_STRING, IDC_SHORTCUT, L"Create desktop shortcut");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, g->installed ? MF_STRING : dis, IDC_UNINSTALL, L"Uninstall...");
}

static void DispatchMenuCmd(HWND hwnd, int cmd) {
    if (!cmd) return;
    if (cmd == IDC_SHORTCUT) CreateShortcutForSelected(hwnd);
    else if (cmd == IDC_FORCE_REFRESH) RunConsole(hwnd, L"Force refresh metadata", L"list --force-refresh", TRUE, FALSE);
    else if (cmd == IDC_AUTH) RunConsole(hwnd, L"Legendary Auth", L"auth", TRUE, TRUE);
    else if (cmd == IDC_EOS_INSTALL_UPDATE || cmd == IDC_EOS_INFO || cmd == IDC_EOS_REMOVE) RunEosAction(hwnd, cmd);
    else if (cmd == IDC_THEME_AUTO) ApplyTheme(hwnd, 0);
    else if (cmd == IDC_THEME_LIGHT) ApplyTheme(hwnd, 1);
    else if (cmd == IDC_THEME_DARK) ApplyTheme(hwnd, 2);
#ifdef WITH_DOWNLOADER
    else if (cmd == IDC_DOWNLOAD_LEGENDARY) DownloadLegendary(hwnd);
    else if (cmd == IDC_SELF_UPDATE) SelfUpdate(hwnd);
#endif
    else RunForSelected(hwnd, cmd);
}

static void ShowButtonMenu(HWND hwnd, int buttonId, HMENU menu) {
    RECT r; GetWindowRect(GetDlgItem(hwnd, buttonId), &r);
    int cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_BOTTOMALIGN, r.left, r.top, 0, hwnd, NULL);
    DestroyMenu(menu);
    DispatchMenuCmd(hwnd, cmd);
}

static void ShowGameMenu(HWND hwnd) {
    HMENU menu = CreatePopupMenu();
    BuildGameMenu(menu);
    ShowButtonMenu(hwnd, IDC_GAME_MENU, menu);
}

static void ShowToolsMenu(HWND hwnd) {
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, IDC_AUTH, L"Login / Auth");
    HMENU eos = CreatePopupMenu();
    AppendMenuW(eos, MF_STRING, IDC_EOS_INSTALL_UPDATE, L"Install / Update EOS Overlay");
    AppendMenuW(eos, MF_STRING, IDC_EOS_INFO, L"EOS Overlay info");
    AppendMenuW(eos, MF_SEPARATOR, 0, NULL);
    AppendMenuW(eos, MF_STRING, IDC_EOS_REMOVE, L"Remove EOS Overlay...");
    AppendMenuW(menu, MF_POPUP, (UINT_PTR)eos, L"EOS Overlay");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    HMENU theme = CreatePopupMenu();
    AppendMenuW(theme, MF_STRING | (themeOverride == 0 ? MF_CHECKED : 0), IDC_THEME_AUTO, L"Auto");
    AppendMenuW(theme, MF_STRING | (themeOverride == 1 ? MF_CHECKED : 0), IDC_THEME_LIGHT, L"Light");
    AppendMenuW(theme, MF_STRING | (themeOverride == 2 ? MF_CHECKED : 0), IDC_THEME_DARK, L"Dark");
    AppendMenuW(menu, MF_POPUP, (UINT_PTR)theme, L"Theme");
#ifdef WITH_DOWNLOADER
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, IDC_DOWNLOAD_LEGENDARY, L"Update Legendary");
    AppendMenuW(menu, MF_STRING, IDC_SELF_UPDATE, L"Update LegendaryGUI");
#endif
    ShowButtonMenu(hwnd, IDC_TOOLS_MENU, menu);
}


static void SanitizeFilename(wchar_t *s) {
    for (wchar_t *p = s; *p; p++) {
        if (wcschr(L"\\/:*?\"<>|", *p)) *p = L'-';
    }
    while (s[0] && (s[wcslen(s)-1] == L' ' || s[wcslen(s)-1] == L'.')) s[wcslen(s)-1] = 0;
}

static BOOL EndsWithNoCase(const wchar_t *s, const wchar_t *suffix) {
    size_t a = wcslen(s), b = wcslen(suffix);
    return a >= b && _wcsicmp(s + a - b, suffix) == 0;
}

static void FindIconExeRecursive(const wchar_t *dir, int depth, wchar_t *best, unsigned long long *bestSize) {
    if (depth > 4) return;
    wchar_t pattern[MAX_PATH];
    _snwprintf(pattern, MAX_PATH - 1, L"%s\\*", dir);
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pattern, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        wchar_t path[MAX_PATH];
        _snwprintf(path, MAX_PATH - 1, L"%s\\%s", dir, fd.cFileName);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            FindIconExeRecursive(path, depth + 1, best, bestSize);
        } else if (EndsWithNoCase(fd.cFileName, L".exe")) {
            if (ContainsNoCase(fd.cFileName, L"crash") || ContainsNoCase(fd.cFileName, L"unins") ||
                ContainsNoCase(fd.cFileName, L"redist") || ContainsNoCase(fd.cFileName, L"setup") ||
                ContainsNoCase(fd.cFileName, L"dxsetup") || ContainsNoCase(fd.cFileName, L"vcredist")) continue;
            unsigned long long size = ((unsigned long long)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
            if (size > *bestSize) {
                *bestSize = size;
                wcsncpy(best, path, MAX_PATH - 1);
            }
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}


#ifdef WITH_DOWNLOADER
#include <wininet.h>
#include <bcrypt.h>
static BOOL HttpGet(const wchar_t *url, char **out, DWORD *outLen) {
    HINTERNET net = InternetOpenW(L"LegendaryGUI-" LGUI_VARIANT_NAME, INTERNET_OPEN_TYPE_PRECONFIG, NULL, NULL, 0);
    if (!net) return FALSE;
    const wchar_t *headers = L"Accept: application/vnd.github+json\r\nUser-Agent: LegendaryGUI-" LGUI_VARIANT_NAME "\r\n";
    HINTERNET req = InternetOpenUrlW(net, url, headers, (DWORD)-1L, INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE | INTERNET_FLAG_SECURE, 0);
    if (!req) { InternetCloseHandle(net); return FALSE; }
    DWORD cap = 1 << 20, len = 0;
    char *buf = malloc(cap);
    if (!buf) { InternetCloseHandle(req); InternetCloseHandle(net); return FALSE; }
    for (;;) {
        if (len + 65536 > cap) { cap *= 2; char *nb = realloc(buf, cap); if (!nb) { free(buf); InternetCloseHandle(req); InternetCloseHandle(net); return FALSE; } buf = nb; }
        DWORD read = 0;
        if (!InternetReadFile(req, buf + len, 65536, &read)) { free(buf); InternetCloseHandle(req); InternetCloseHandle(net); return FALSE; }
        if (read == 0) break;
        len += read;
    }
    InternetCloseHandle(req); InternetCloseHandle(net);
    buf[len] = 0; *out = buf; *outLen = len;
    return TRUE;
}
static BOOL JsonStringAfter(const char *start, const char *key, wchar_t *out, size_t cap) {
    const char *p = strstr(start, key);
    if (!p) return FALSE;
    p = strchr(p + strlen(key), ':');
    if (!p) return FALSE;
    p++;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    if (*p != '"') return FALSE;
    p++;
    size_t n = 0;
    while (*p && *p != '"' && n + 1 < cap) {
        if (*p == '\\' && p[1]) p++;
        out[n++] = (wchar_t)(unsigned char)*p++;
    }
    out[n] = 0;
    return n > 0;
}
static BOOL Sha256File(const wchar_t *path, wchar_t *hex, size_t cap) {
    BCRYPT_ALG_HANDLE alg = NULL; BCRYPT_HASH_HANDLE hash = NULL;
    if (!BCRYPT_SUCCESS(BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, NULL, 0))) return FALSE;
    DWORD objLen = 0, dataLen = 0;
    BCryptGetProperty(alg, BCRYPT_OBJECT_LENGTH, (PUCHAR)&objLen, sizeof(objLen), &dataLen, 0);
    PUCHAR obj = malloc(objLen);
    BOOL ok = FALSE;
    if (obj && BCRYPT_SUCCESS(BCryptCreateHash(alg, &hash, obj, objLen, NULL, 0, 0))) {
        FILE *f = _wfopen(path, L"rb");
        if (f) {
            unsigned char buf[65536]; size_t n;
            ok = TRUE;
            while ((n = fread(buf, 1, sizeof(buf), f)) > 0) {
                if (!BCRYPT_SUCCESS(BCryptHashData(hash, buf, (ULONG)n, 0))) { ok = FALSE; break; }
            }
            fclose(f);
            unsigned char digest[32];
            if (ok && BCRYPT_SUCCESS(BCryptFinishHash(hash, digest, 32, 0))) {
                const wchar_t *digits = L"0123456789abcdef";
                if (cap > 64) {
                    for (int i = 0; i < 32; i++) { hex[i*2] = digits[digest[i] >> 4]; hex[i*2+1] = digits[digest[i] & 15]; }
                    hex[64] = 0;
                } else ok = FALSE;
            } else ok = FALSE;
        }
    }
    if (hash) BCryptDestroyHash(hash);
    free(obj);
    BCryptCloseAlgorithmProvider(alg, 0);
    return ok;
}
static BOOL ParseVersion(const wchar_t *tag, int v[3]);
static BOOL CurrentLegendaryVersion(wchar_t *out, size_t cap) {
    out[0] = 0;
    if (!LegendaryExeExists()) return FALSE;
    wchar_t *text = CaptureLegendary(L"-V");
    if (!text) return FALSE;
    BOOL ok = FALSE;
    for (wchar_t *p = text; *p && !ok; p++) {
        if (*p >= L'0' && *p <= L'9') {
            wchar_t cand[64]; int n = 0;
            wchar_t *q = p;
            while ((*q >= L'0' && *q <= L'9') || *q == L'.') { if (n < 63) cand[n++] = *q; q++; }
            cand[n] = 0;
            int v[3];
            if (wcschr(cand, L'.') && ParseVersion(cand, v)) {
                _snwprintf(out, cap - 1, L"%d.%d.%d", v[0], v[1], v[2]);
                ok = TRUE;
            }
        }
    }
    free(text);
    return ok;
}
static void DownloadLegendary(HWND hwnd) {
    SetStatus(L"Checking latest Legendary release on GitHub...");
    UpdateWindow(hStatus);
    char *json = NULL; DWORD jsonLen = 0;
    if (!HttpGet(L"https://api.github.com/repos/legendary-gl/legendary/releases/latest", &json, &jsonLen)) {
        MessageBoxW(hwnd, L"Could not reach GitHub latest-release API.", L"LegendaryGUI Downloader", MB_OK | MB_ICONERROR);
        return;
    }
    wchar_t tag[128] = L"", url[2048] = L"", digest[256] = L"";
    JsonStringAfter(json, "\"tag_name\"", tag, 128);
    char *asset = strstr(json, "\"legendary_windows_x64.exe\"");
    BOOL found = asset && JsonStringAfter(asset, "\"browser_download_url\"", url, 2048);
    if (asset) JsonStringAfter(asset, "\"digest\"", digest, 256);
    free(json);
    if (!found) {
        MessageBoxW(hwnd, L"Latest Legendary release has no legendary_windows_x64.exe asset.", L"LegendaryGUI Downloader", MB_OK | MB_ICONERROR);
        return;
    }
    wchar_t currentVer[64] = L"";
    BOOL haveCurrent = CurrentLegendaryVersion(currentVer, 64);
    if (haveCurrent && tag[0]) {
        int latest[3], current[3];
        ParseVersion(tag, latest);
        ParseVersion(currentVer, current);
        int cmp = 0;
        for (int i = 0; i < 3 && !cmp; i++) cmp = (latest[i] > current[i]) - (latest[i] < current[i]);
        if (cmp <= 0) {
            wchar_t doneMsg[256];
            _snwprintf(doneMsg, 255, L"Legendary v%s is already the latest release.", currentVer);
            MessageBoxW(hwnd, doneMsg, L"Update Legendary", MB_OK | MB_ICONINFORMATION);
            SetStatus(L"Legendary is up to date.");
            return;
        }
    }
    wchar_t msg[2600];
    if (haveCurrent)
        _snwprintf(msg, 2599, L"Update Legendary v%s to %s?\n\n%s\n\nTarget: %s\\legendary_windows_x64.exe\nExisting file will be backed up as .bak.", currentVer, tag, url, selfDirGlobal);
    else
        _snwprintf(msg, 2599, L"Download Legendary %s from official GitHub release?\n\n%s\n\nTarget: %s\\legendary_windows_x64.exe\nExisting file will be backed up as .bak.", tag, url, selfDirGlobal);
    if (MessageBoxW(hwnd, msg, L"Get / Update Legendary", MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    wchar_t tmp[MAX_PATH], target[MAX_PATH], backup[MAX_PATH];
    _snwprintf(tmp, MAX_PATH - 1, L"%s\\legendary_windows_x64.exe.download", selfDirGlobal);
    _snwprintf(target, MAX_PATH - 1, L"%s\\legendary_windows_x64.exe", selfDirGlobal);
    _snwprintf(backup, MAX_PATH - 1, L"%s\\legendary_windows_x64.exe.bak", selfDirGlobal);
    SetStatus(L"Downloading Legendary...");
    UpdateWindow(hStatus);
    char *data = NULL; DWORD dataLen = 0;
    if (!HttpGet(url, &data, &dataLen) || dataLen < 1024 * 1024) {
        free(data);
        MessageBoxW(hwnd, L"Download failed or file is suspiciously small.", L"LegendaryGUI Downloader", MB_OK | MB_ICONERROR);
        return;
    }
    FILE *f = _wfopen(tmp, L"wb");
    BOOL wrote = f && fwrite(data, 1, dataLen, f) == dataLen;
    if (f) fclose(f);
    free(data);
    if (!wrote) { DeleteFileW(tmp); MessageBoxW(hwnd, L"Could not write downloaded file.", L"LegendaryGUI Downloader", MB_OK | MB_ICONERROR); return; }
    if (wcsncmp(digest, L"sha256:", 7) == 0) {
        wchar_t hex[80] = L"";
        if (!Sha256File(tmp, hex, 80) || _wcsicmp(hex, digest + 7) != 0) {
            DeleteFileW(tmp);
            MessageBoxW(hwnd, L"SHA-256 mismatch. Download deleted, existing Legendary untouched.", L"LegendaryGUI Downloader", MB_OK | MB_ICONERROR);
            return;
        }
    }
    DeleteFileW(backup);
    if (GetFileAttributesW(target) != INVALID_FILE_ATTRIBUTES && !MoveFileW(target, backup)) {
        DeleteFileW(tmp);
        MessageBoxW(hwnd, L"Could not back up existing Legendary exe. Is it running?", L"LegendaryGUI Downloader", MB_OK | MB_ICONERROR);
        return;
    }
    if (!MoveFileW(tmp, target)) {
        MoveFileW(backup, target);
        MessageBoxW(hwnd, L"Could not install downloaded Legendary exe. Backup restored.", L"LegendaryGUI Downloader", MB_OK | MB_ICONERROR);
        return;
    }
    SetWindowTextW(hExe, target);
    wchar_t done[512];
    _snwprintf(done, 511, L"Legendary %s downloaded and verified.\n\n%s", tag, target);
    MessageBoxW(hwnd, done, L"LegendaryGUI Downloader", MB_OK | MB_ICONINFORMATION);
    onboardState = 0;
    RefreshLibrary(hwnd); /* discovers login state: games, or Log in button */
}
static BOOL ParseVersion(const wchar_t *tag, int v[3]) {
    const wchar_t *p = tag;
    if (*p == L'v' || *p == L'V') p++;
    v[0] = v[1] = v[2] = 0;
    for (int i = 0; i < 3; i++) {
        if (*p < L'0' || *p > L'9') return i > 0;
        while (*p >= L'0' && *p <= L'9') v[i] = v[i] * 10 + (*p++ - L'0');
        if (*p == L'.') p++;
    }
    return TRUE;
}
static void SelfUpdate(HWND hwnd) {
    SetStatus(L"Checking latest LegendaryGUI release on GitHub...");
    UpdateWindow(hStatus);
    char *json = NULL; DWORD jsonLen = 0;
    if (!HttpGet(L"https://api.github.com/repos/RustySpyky/LegendaryGUI/releases/latest", &json, &jsonLen)) {
        MessageBoxW(hwnd, L"Could not reach GitHub latest-release API.", L"LegendaryGUI update", MB_OK | MB_ICONERROR);
        return;
    }
    wchar_t tag[128] = L"", url[2048] = L"", digest[256] = L"";
    JsonStringAfter(json, "\"tag_name\"", tag, 128);
    char *asset = strstr(json, "\"" LGUI_SELF_ASSET "\"");
    BOOL found = asset && JsonStringAfter(asset, "\"browser_download_url\"", url, 2048);
    if (asset) JsonStringAfter(asset, "\"digest\"", digest, 256);
    free(json);
    if (!found || !tag[0]) {
        MessageBoxW(hwnd, L"Latest LegendaryGUI release has no " LGUI_SELF_ASSET_W L" asset.", L"LegendaryGUI update", MB_OK | MB_ICONERROR);
        return;
    }
    int latest[3], current[3];
    ParseVersion(tag, latest);
    ParseVersion(LGUI_VERSION, current);
    int cmp = 0;
    for (int i = 0; i < 3 && !cmp; i++) cmp = (latest[i] > current[i]) - (latest[i] < current[i]);
    if (cmp <= 0) {
        wchar_t msg[256];
        _snwprintf(msg, 255, L"LegendaryGUI v%s is already the latest release.", LGUI_VERSION);
        MessageBoxW(hwnd, msg, L"LegendaryGUI update", MB_OK | MB_ICONINFORMATION);
        SetStatus(L"LegendaryGUI is up to date.");
        return;
    }
    wchar_t selfPath[MAX_PATH] = L"";
    GetModuleFileNameW(NULL, selfPath, MAX_PATH);
    wchar_t msg[2600];
    _snwprintf(msg, 2599, L"Update LegendaryGUI v%s to %s?\n\n%s\n\nTarget: %s\nThe current exe is renamed to .old, the new one takes its place and relaunches.", LGUI_VERSION, tag, url, selfPath);
    if (MessageBoxW(hwnd, msg, L"Update LegendaryGUI", MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    wchar_t tmp[MAX_PATH], oldPath[MAX_PATH];
    _snwprintf(tmp, MAX_PATH - 1, L"%s.new", selfPath);
    _snwprintf(oldPath, MAX_PATH - 1, L"%s.old", selfPath);
    SetStatus(L"Downloading LegendaryGUI update...");
    UpdateWindow(hStatus);
    char *data = NULL; DWORD dataLen = 0;
    if (!HttpGet(url, &data, &dataLen) || dataLen < 32768) {
        free(data);
        MessageBoxW(hwnd, L"Download failed or file is suspiciously small.", L"LegendaryGUI update", MB_OK | MB_ICONERROR);
        return;
    }
    FILE *f = _wfopen(tmp, L"wb");
    BOOL wrote = f && fwrite(data, 1, dataLen, f) == dataLen;
    if (f) fclose(f);
    free(data);
    if (!wrote) { DeleteFileW(tmp); MessageBoxW(hwnd, L"Could not write downloaded update.", L"LegendaryGUI update", MB_OK | MB_ICONERROR); return; }
    if (wcsncmp(digest, L"sha256:", 7) == 0) {
        wchar_t hex[80] = L"";
        if (!Sha256File(tmp, hex, 80) || _wcsicmp(hex, digest + 7) != 0) {
            DeleteFileW(tmp);
            MessageBoxW(hwnd, L"SHA-256 mismatch. Update deleted, current LegendaryGUI untouched.", L"LegendaryGUI update", MB_OK | MB_ICONERROR);
            return;
        }
    }
    DeleteFileW(oldPath);
    if (!MoveFileW(selfPath, oldPath)) {
        DeleteFileW(tmp);
        MessageBoxW(hwnd, L"Could not rename the running exe to .old. Update aborted.", L"LegendaryGUI update", MB_OK | MB_ICONERROR);
        return;
    }
    if (!MoveFileW(tmp, selfPath)) {
        MoveFileW(oldPath, selfPath);
        DeleteFileW(tmp);
        MessageBoxW(hwnd, L"Could not move the new exe into place. Previous version restored.", L"LegendaryGUI update", MB_OK | MB_ICONERROR);
        return;
    }
    STARTUPINFOW si; PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si)); ZeroMemory(&pi, sizeof(pi));
    si.cb = sizeof(si);
    wchar_t cmd[MAX_PATH + 4] = L"";
    QuoteArg(cmd, MAX_PATH + 4, selfPath);
    if (CreateProcessW(selfPath, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
        CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
        DestroyWindow(hwnd);
    } else {
        MessageBoxW(hwnd, L"Update installed but relaunch failed. Start LegendaryGUI again manually; the .old file can be deleted.", L"LegendaryGUI update", MB_OK | MB_ICONWARNING);
        DestroyWindow(hwnd);
    }
}
#endif

static void CreateShortcutForSelected(HWND hwnd) {
    Game *g = SelectedGame();
    if (!g) { MessageBoxW(hwnd, L"Select a game first.", L"Legendary GUI", MB_OK); return; }
    wchar_t exe[MAX_PATH], base[MAX_PATH], desktop[MAX_PATH];
    GetWindowTextW(hExe, exe, MAX_PATH);
    EffectiveBase(base, MAX_PATH);
    if (FAILED(SHGetFolderPathW(NULL, CSIDL_DESKTOPDIRECTORY, NULL, 0, desktop))) {
        MessageBoxW(hwnd, L"Could not find Desktop folder.", L"Legendary GUI", MB_OK | MB_ICONERROR);
        return;
    }
    wchar_t name[320]; wcsncpy(name, g->title, 319); name[319] = 0; SanitizeFilename(name);
    wchar_t linkPath[MAX_PATH];
    _snwprintf(linkPath, MAX_PATH - 1, L"%s\\%s.lnk", desktop, name[0] ? name : g->app);

    wchar_t iconPath[MAX_PATH]; wcsncpy(iconPath, exe, MAX_PATH - 1); iconPath[MAX_PATH-1] = 0;
    if (g->installed) {
        wchar_t best[MAX_PATH] = L""; unsigned long long bestSize = 0;
        wchar_t pattern[MAX_PATH]; _snwprintf(pattern, MAX_PATH - 1, L"%s\\*", base);
        WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(pattern, &fd);
        if (h != INVALID_HANDLE_VALUE) {
            do {
                if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
                if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
                wchar_t firstWord[64] = L""; wcsncpy(firstWord, g->title, 63);
                wchar_t *space = wcschr(firstWord, L' '); if (space) *space = 0;
                SanitizeFilename(firstWord);
                if (firstWord[0] && ContainsNoCase(fd.cFileName, firstWord)) {
                    wchar_t dir[MAX_PATH]; _snwprintf(dir, MAX_PATH - 1, L"%s\\%s", base, fd.cFileName);
                    FindIconExeRecursive(dir, 0, best, &bestSize);
                }
            } while (FindNextFileW(h, &fd));
            FindClose(h);
        }
        if (best[0]) wcsncpy(iconPath, best, MAX_PATH - 1);
    }

    wchar_t workDir[MAX_PATH]; wcsncpy(workDir, exe, MAX_PATH - 1); workDir[MAX_PATH-1] = 0;
    wchar_t *slash = wcsrchr(workDir, L'\\'); if (slash) *slash = 0;
    wchar_t args[512]; _snwprintf(args, 511, L"launch %s", g->app);

    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    IShellLinkW *link = NULL;
    static const GUID myCLSID_ShellLink = {0x00021401,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}};
    static const GUID myIID_IShellLinkW = {0x000214F9,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}};
    static const GUID myIID_IPersistFile = {0x0000010B,0x0000,0x0000,{0xC0,0x00,0x00,0x00,0x00,0x00,0x00,0x46}};
    HRESULT hr = CoCreateInstance(&myCLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, &myIID_IShellLinkW, (void**)&link);
    if (SUCCEEDED(hr)) {
        link->lpVtbl->SetPath(link, exe);
        link->lpVtbl->SetArguments(link, args);
        link->lpVtbl->SetWorkingDirectory(link, workDir);
        link->lpVtbl->SetIconLocation(link, iconPath, 0);
        link->lpVtbl->SetDescription(link, g->title);
        IPersistFile *file = NULL;
        hr = link->lpVtbl->QueryInterface(link, &myIID_IPersistFile, (void**)&file);
        if (SUCCEEDED(hr)) {
            hr = file->lpVtbl->Save(file, linkPath, TRUE);
            file->lpVtbl->Release(file);
        }
        link->lpVtbl->Release(link);
    }
    CoUninitialize();
    if (SUCCEEDED(hr)) {
        wchar_t msg[640];
        _snwprintf(msg, 639, L"Shortcut created on Desktop:\n%s\n\nTarget: %s %s\nIcon: %s", linkPath, exe, args, iconPath);
        MessageBoxW(hwnd, msg, L"Legendary GUI", MB_OK);
    } else {
        MessageBoxW(hwnd, L"Could not create shortcut.", L"Legendary GUI", MB_OK | MB_ICONERROR);
    }
}

static HWND MakeLabel(HWND parent, const wchar_t *text, int x, int y, int w) {
    HWND h = CreateWindowW(L"STATIC", text, WS_CHILD | WS_VISIBLE, x, y, w, 20, parent, NULL, NULL, NULL);
#ifdef WITH_MODERN
    if (fontModernLabel) SendMessageW(h, WM_SETFONT, (WPARAM)fontModernLabel, TRUE);
#endif
    return h;
}
static HWND MakeEdit(HWND parent, const wchar_t *text, int x, int y, int w, int id) {
#ifdef WITH_MODERN
    /* Borderless edit; ModernEditProc paints the rounded filled field
       (non-client area) and insets the text. No classic white box. */
    HWND h = CreateWindowExW(0, L"EDIT", text, WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, x, y, w, 42, parent, (HMENU)(INT_PTR)id, NULL, NULL);
    SetWindowSubclass(h, ModernEditProc, 2, 0);
    SetWindowPos(h, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    return h;
#else
    return CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", text, WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, x, y, w, 26, parent, (HMENU)(INT_PTR)id, NULL, NULL);
#endif
}
static HWND MakeButton(HWND parent, const wchar_t *text, int x, int y, int w, int id) {
#ifdef WITH_MODERN
    HWND h = CreateWindowW(L"BUTTON", text, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, x, y, w, 44, parent, (HMENU)(INT_PTR)id, NULL, NULL);
    SetWindowSubclass(h, ModernButtonProc, 3, 0);
    return h;
#else
    return CreateWindowW(L"BUTTON", text, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, x, y, w, 34, parent, (HMENU)(INT_PTR)id, NULL, NULL);
#endif
}

static void Layout(HWND hwnd) {
    RECT r; GetClientRect(hwnd, &r);
    int w = r.right, h = r.bottom;
#ifdef WITH_MODERN
    MoveWindow(hList, 16, 204, w - 32, h - 204 - 100, TRUE);
    if (hWinClose) {
        MoveWindow(hWinMin, w - 138, 0, 46, MODERN_TITLE_H, TRUE);
        MoveWindow(hWinMax, w - 92, 0, 46, MODERN_TITLE_H, TRUE);
        MoveWindow(hWinClose, w - 46, 0, 46, MODERN_TITLE_H, TRUE);
    }
    if (hList) {
        /* Column = list client width (scrollbar excluded), otherwise the
           column overflows and a stray horizontal scrollbar appears. */
        RECT lc; GetClientRect(hList, &lc);
        ListView_SetColumnWidth(hList, 0, lc.right > 0 ? lc.right : w - 32);
    }
#else
    MoveWindow(hList, 12, 140, w - 24, h - 140 - 92, TRUE);
#endif
#ifdef WITH_MODERN
    MoveWindow(hStatus, 16, h - 30, w - 32, 22, TRUE);
#else
    MoveWindow(hStatus, 12, h - 30, w - 24, 22, TRUE);
#endif
#ifdef WITH_MODERN
    LayoutBottomSheet(hwnd);
#endif
}


#ifdef WITH_MODERN
/* --- Modern variant: Material/flat pill rows, touch targets, bottom sheet.
   Same data, same Legendary commands; only presentation and gestures differ.
   Classic offline/Downloader builds compile none of this. --- */
static void FormatInstalledPill(Game *g, wchar_t *out, size_t cap) {
    if (g->installSize > 0) {
        double gib = g->installSize / (1024.0 * 1024.0 * 1024.0);
        if (gib >= 1.0) _snwprintf(out, cap - 1, L"%.2f GiB", gib);
        else _snwprintf(out, cap - 1, L"%.0f MiB", g->installSize / (1024.0 * 1024.0));
    } else if (g->installed) {
        wcsncpy(out, L"Installed", cap - 1);
    } else {
        wcsncpy(out, L"Install", cap - 1);
    }
    out[cap - 1] = 0;
}


static COLORREF BlendColor(COLORREF a, COLORREF b, int pctB) {
    int r = GetRValue(a) + (GetRValue(b) - GetRValue(a)) * pctB / 100;
    int g = GetGValue(a) + (GetGValue(b) - GetGValue(a)) * pctB / 100;
    int bl = GetBValue(a) + (GetBValue(b) - GetBValue(a)) * pctB / 100;
    return RGB(r, g, bl);
}

/* Rounded filled Material field. The EDIT itself stays a real edit
   (typing, paste, selection, cue banner); its non-client area is the
   padding + rounded outline, painted here. Client bg comes from
   WM_CTLCOLOREDIT (brushField), matching the fill. */
static LRESULT CALLBACK ModernEditProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
                                       UINT_PTR id, DWORD_PTR data) {
    (void)id; (void)data;
    BOOL isSearch = (GetDlgCtrlID(hwnd) == IDC_SEARCH);
    if (msg == WM_NCCALCSIZE) {
        if (wp) {
            NCCALCSIZE_PARAMS *nc = (NCCALCSIZE_PARAMS*)lp;
            nc->rgrc[0].left += isSearch ? 40 : 16;
            nc->rgrc[0].right -= 14;
            nc->rgrc[0].top += 10;
            nc->rgrc[0].bottom -= 10;
            return 0;
        }
    } else if (msg == WM_NCPAINT) {
        HDC dc = GetWindowDC(hwnd);
        if (dc) {
            RECT wr; GetWindowRect(hwnd, &wr);
            int w = wr.right - wr.left, h = wr.bottom - wr.top;
            RECT full = {0, 0, w, h};
            FillRect(dc, &full, brushBg);
            BOOL focused = (GetFocus() == hwnd);
            BOOL enabled = IsWindowEnabled(hwnd);
            COLORREF fill = enabled ? colField : BlendColor(colField, colBg, 55);
            COLORREF border = !enabled ? colBorder
                            : focused ? colAccent
                            : (modernEditHover == hwnd) ? BlendColor(colBorder, colText, 35)
                            : colBorder;
            HBRUSH fb = CreateSolidBrush(fill);
            HPEN bp = CreatePen(PS_SOLID, focused ? 2 : 1, border);
            HGDIOBJ ob = SelectObject(dc, fb), op = SelectObject(dc, bp);
            int inset = focused ? 1 : 0;
            RoundRect(dc, inset, inset, w - inset, h - inset, 24, 24);
            SelectObject(dc, ob); SelectObject(dc, op);
            DeleteObject(fb); DeleteObject(bp);
            if (isSearch) { /* magnifier glyph in the left padding */
                HPEN mp = CreatePen(PS_SOLID, 2, focused ? colAccent : colMuted);
                HGDIOBJ omp = SelectObject(dc, mp);
                HGDIOBJ omb = SelectObject(dc, GetStockObject(NULL_BRUSH));
                Ellipse(dc, 14, h / 2 - 8, 28, h / 2 + 6);
                MoveToEx(dc, 26, h / 2 + 4, NULL); LineTo(dc, 32, h / 2 + 10);
                SelectObject(dc, omp); SelectObject(dc, omb); DeleteObject(mp);
            }
            ReleaseDC(hwnd, dc);
        }
        return 0;
    } else if (msg == WM_SETFOCUS || msg == WM_KILLFOCUS) {
        LRESULT r = DefSubclassProc(hwnd, msg, wp, lp);
        RedrawWindow(hwnd, NULL, NULL, RDW_FRAME | RDW_INVALIDATE);
        return r;
    } else if (msg == WM_MOUSEMOVE) {
        if (modernEditHover != hwnd) {
            modernEditHover = hwnd;
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
            RedrawWindow(hwnd, NULL, NULL, RDW_FRAME | RDW_INVALIDATE);
        }
    } else if (msg == WM_MOUSELEAVE) {
        if (modernEditHover == hwnd) modernEditHover = NULL;
        RedrawWindow(hwnd, NULL, NULL, RDW_FRAME | RDW_INVALIDATE);
        return 0;
    } else if (msg == WM_ERASEBKGND) {
        RECT r; GetClientRect(hwnd, &r);
        FillRect((HDC)wp, &r, brushField);
        return 1;
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

/* Hover tracking for owner-drawn Modern buttons and switches, so
   WM_DRAWITEM can lighten on hover. Pressed/focus come from itemState. */
static LRESULT CALLBACK ModernButtonProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
                                         UINT_PTR id, DWORD_PTR data) {
    (void)id; (void)data;
    if (msg == WM_MOUSEMOVE) {
        if (modernHover != hwnd) {
            HWND old = modernHover;
            modernHover = hwnd;
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
            if (old) InvalidateRect(old, NULL, TRUE);
            InvalidateRect(hwnd, NULL, TRUE);
        }
    } else if (msg == WM_MOUSELEAVE) {
        if (modernHover == hwnd) modernHover = NULL;
        InvalidateRect(hwnd, NULL, TRUE);
        return 0;
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

/* Material switch instead of a classic checkbox square. */
static void DrawModernSwitch(DRAWITEMSTRUCT *di, const wchar_t *text, BOOL checked) {
    FillRect(di->hDC, &di->rcItem, brushBg);
    BOOL hover = (modernHover == di->hwndItem);
    BOOL pressed = (di->itemState & ODS_SELECTED) != 0;
    BOOL focused = (di->itemState & ODS_FOCUS) != 0;
    int cy = (di->rcItem.top + di->rcItem.bottom) / 2;
    RECT track = { di->rcItem.left + 2, cy - 14, di->rcItem.left + 54, cy + 14 };
    COLORREF trackBg = checked ? colAccent
                     : hover ? BlendColor(colBorder, colSurface, 35)
                     : BlendColor(colBorder, colSurface, 55);
    if (pressed) trackBg = BlendColor(trackBg, colText, 12);
    HBRUSH tb = CreateSolidBrush(trackBg);
    HPEN tp = CreatePen(PS_SOLID, focused ? 2 : 1, focused ? colAccent : trackBg);
    HGDIOBJ ob = SelectObject(di->hDC, tb), op = SelectObject(di->hDC, tp);
    RoundRect(di->hDC, track.left, track.top, track.right, track.bottom, 28, 28);
    int thumbD = pressed ? 20 : 22;
    int tx = checked ? track.right - 3 - thumbD : track.left + 3;
    COLORREF thumbBg = checked ? RGB(255,255,255) : colSurface;
    HBRUSH thb = CreateSolidBrush(thumbBg);
    HPEN thp = CreatePen(PS_SOLID, 1, checked ? colAccent : colBorder);
    SelectObject(di->hDC, thb); SelectObject(di->hDC, thp);
    Ellipse(di->hDC, tx, cy - thumbD / 2, tx + thumbD, cy + thumbD / 2);
    if (checked) { /* tick inside the thumb */
        HPEN tick = CreatePen(PS_SOLID, 2, colAccent);
        SelectObject(di->hDC, tick);
        MoveToEx(di->hDC, tx + 6, cy, NULL);
        LineTo(di->hDC, tx + 10, cy + 4);
        LineTo(di->hDC, tx + 16, cy - 5);
        SelectObject(di->hDC, op); DeleteObject(tick);
    }
    SelectObject(di->hDC, ob); SelectObject(di->hDC, op);
    DeleteObject(tb); DeleteObject(tp); DeleteObject(thb); DeleteObject(thp);
    SetBkMode(di->hDC, TRANSPARENT);
    SetTextColor(di->hDC, colText);
    SelectObject(di->hDC, fontTitle);
    RECT tr = di->rcItem; tr.left += 64;
    DrawTextW(di->hDC, text, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
}

/* Custom title bar glyphs: minimize / maximize-restore / close. */
static void DrawModernWindowButton(DRAWITEMSTRUCT *di) {
    BOOL hover = (modernHover == di->hwndItem);
    BOOL pressed = (di->itemState & ODS_SELECTED) != 0;
    BOOL isClose = (di->CtlID == IDC_WIN_CLOSE);
    COLORREF bg = colBg;
    COLORREF fg = colText;
    if (hover || pressed) {
        if (isClose) { bg = pressed ? RGB(190,10,28) : RGB(232,17,35); fg = RGB(255,255,255); }
        else bg = BlendColor(colBg, colText, pressed ? 18 : 10);
    }
    HBRUSH bb = CreateSolidBrush(bg);
    FillRect(di->hDC, &di->rcItem, bb); DeleteObject(bb);
    int cx = (di->rcItem.left + di->rcItem.right) / 2;
    int cy = (di->rcItem.top + di->rcItem.bottom) / 2;
    HPEN pen = CreatePen(PS_SOLID, 1, fg);
    HGDIOBJ op = SelectObject(di->hDC, pen);
    HGDIOBJ ob = SelectObject(di->hDC, GetStockObject(NULL_BRUSH));
    if (di->CtlID == IDC_WIN_MIN) {
        MoveToEx(di->hDC, cx - 6, cy, NULL); LineTo(di->hDC, cx + 7, cy);
    } else if (di->CtlID == IDC_WIN_MAX) {
        if (IsZoomed(GetParent(di->hwndItem))) {
            Rectangle(di->hDC, cx - 3, cy - 6, cx + 7, cy + 4);
            Rectangle(di->hDC, cx - 7, cy - 2, cx + 3, cy + 7);
            /* knock out overlap so the restore glyph reads cleanly */
            HBRUSH kb = CreateSolidBrush(bg);
            RECT kr = { cx - 6, cy - 1, cx + 2, cy + 6 };
            FillRect(di->hDC, &kr, kb); DeleteObject(kb);
            Rectangle(di->hDC, cx - 7, cy - 2, cx + 3, cy + 7);
        } else {
            Rectangle(di->hDC, cx - 6, cy - 6, cx + 7, cy + 7);
        }
    } else { /* close */
        MoveToEx(di->hDC, cx - 6, cy - 6, NULL); LineTo(di->hDC, cx + 7, cy + 7);
        MoveToEx(di->hDC, cx + 6, cy - 6, NULL); LineTo(di->hDC, cx - 7, cy + 7);
    }
    SelectObject(di->hDC, op); SelectObject(di->hDC, ob); DeleteObject(pen);
    if (di->itemState & ODS_FOCUS) {
        RECT fr = di->rcItem; InflateRect(&fr, -3, -3);
        DrawFocusRect(di->hDC, &fr);
    }
}

static void DrawPill(HDC dc, RECT cell, const wchar_t *text, COLORREF bg, COLORREF fg) {
    RECT pill = cell;
    pill.left += 6; pill.right -= 6;
    pill.top += (cell.bottom - cell.top - 30) / 2;
    pill.bottom = pill.top + 30;
    HBRUSH brush = CreateSolidBrush(bg);
    HPEN pen = CreatePen(PS_SOLID, 1, bg);
    HGDIOBJ ob = SelectObject(dc, brush);
    HGDIOBJ op = SelectObject(dc, pen);
    RoundRect(dc, pill.left, pill.top, pill.right, pill.bottom, 30, 30);
    SelectObject(dc, ob); SelectObject(dc, op);
    DeleteObject(brush); DeleteObject(pen);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, fg);
    SelectObject(dc, fontPill ? fontPill : fontTitle);
    DrawTextW(dc, text, -1, &pill, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
}

static int PillWidth(HDC dc, const wchar_t *text) {
    SIZE sz; SelectObject(dc, fontPill ? fontPill : fontTitle);
    GetTextExtentPoint32W(dc, text, (int)wcslen(text), &sz);
    return sz.cx + 28;
}
static void DrawPillAt(HDC dc, int right, int cy, const wchar_t *text, COLORREF bg, COLORREF fg) {
    int w = PillWidth(dc, text);
    RECT pill = { right - w, cy - 16, right, cy + 16 };
    HBRUSH brush = CreateSolidBrush(bg);
    HPEN pen = CreatePen(PS_SOLID, 1, bg);
    HGDIOBJ ob = SelectObject(dc, brush);
    HGDIOBJ op = SelectObject(dc, pen);
    RoundRect(dc, pill.left, pill.top, pill.right, pill.bottom, 32, 32);
    SelectObject(dc, ob); SelectObject(dc, op);
    DeleteObject(brush); DeleteObject(pen);
    SetBkMode(dc, TRANSPARENT); SetTextColor(dc, fg);
    SelectObject(dc, fontPill ? fontPill : fontTitle);
    DrawTextW(dc, text, -1, &pill, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}
/* One game = one floating card. No grid, no headers, no hash column:
   title + human subtitle on the left, glass pills on the right. */
static void DrawModernCard(HDC dc, RECT row, Game *g, BOOL selected) {
    /* Hard-clip to this item's rect: a partial row at the top of the list
       must never paint over (or be painted over by) its neighbour. */
    int saved = SaveDC(dc);
    IntersectClipRect(dc, row.left, row.top, row.right, row.bottom);
    HBRUSH bg = CreateSolidBrush(colBg);
    FillRect(dc, &row, bg); DeleteObject(bg);
    RECT card = row;
    card.left += 4; card.right -= 10; card.top += 5; card.bottom -= 5;
    /* soft shadow */
    RECT shadow = card; OffsetRect(&shadow, 0, 3);
    HBRUSH sh = CreateSolidBrush(darkMode ? RGB(10,11,16) : RGB(205,211,224));
    HPEN shp = CreatePen(PS_SOLID, 1, darkMode ? RGB(10,11,16) : RGB(205,211,224));
    HGDIOBJ ob = SelectObject(dc, sh); HGDIOBJ op = SelectObject(dc, shp);
    RoundRect(dc, shadow.left, shadow.top, shadow.right, shadow.bottom, 22, 22);
    SelectObject(dc, ob); SelectObject(dc, op); DeleteObject(sh); DeleteObject(shp);
    /* glass surface: lighter top band over the card body */
    COLORREF body = selected ? (darkMode ? RGB(54,50,38) : RGB(255,243,214)) : colSurface;
    COLORREF glass = selected ? (darkMode ? RGB(66,60,44) : RGB(255,248,228))
                              : (darkMode ? RGB(46,51,68) : RGB(255,255,255));
    HBRUSH cb = CreateSolidBrush(body);
    HPEN cp = CreatePen(PS_SOLID, selected ? 2 : 1, selected ? colAccent : colBorder);
    ob = SelectObject(dc, cb); op = SelectObject(dc, cp);
    RoundRect(dc, card.left, card.top, card.right, card.bottom, 22, 22);
    SelectObject(dc, ob); SelectObject(dc, op); DeleteObject(cb); DeleteObject(cp);
    HRGN clip = CreateRoundRectRgn(card.left + 1, card.top + 1, card.right, card.bottom, 22, 22);
    int savedBand = SaveDC(dc);
    /* Intersect, not replace: keep the item-rect clip from DrawModernCard. */
    ExtSelectClipRgn(dc, clip, RGN_AND);
    RECT band = card; band.bottom = card.top + (card.bottom - card.top) / 2;
    HBRUSH gb = CreateSolidBrush(glass); FillRect(dc, &band, gb); DeleteObject(gb);
    /* accent spine */
    RECT spine = { card.left, card.top, card.left + 6, card.bottom };
    HBRUSH ab = CreateSolidBrush(g->installed ? colAccent : colBorder);
    FillRect(dc, &spine, ab); DeleteObject(ab);
    RestoreDC(dc, savedBand); DeleteObject(clip);
    /* pills, right aligned: date, trophy, size/install */
    int cy = (card.top + card.bottom) / 2;
    int right = card.right - 18;
    const wchar_t *date = g->releaseDate[0] ? g->releaseDate : L"—";
    DrawPillAt(dc, right, cy, date, darkMode ? RGB(52,57,74) : RGB(232,236,244), colText);
    right -= PillWidth(dc, date) + 10;
    if (g->achievements) {
        DrawPillAt(dc, right, cy, L"\U0001F3C6 Trophy", colAccent, RGB(24,20,8));
        right -= PillWidth(dc, L"\U0001F3C6 Trophy") + 10;
    }
    wchar_t pill[40]; FormatInstalledPill(g, pill, 40);
    DrawPillAt(dc, right, cy, pill,
               g->installed ? (darkMode ? RGB(52,57,74) : RGB(232,236,244)) : colAccent,
               g->installed ? colText : RGB(24,20,8));
    right -= PillWidth(dc, pill) + 18;
    /* title + subtitle */
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, colText);
    SelectObject(dc, fontModernTitle ? fontModernTitle : fontTitle);
    RECT tr = { card.left + 24, card.top + 10, right, card.top + 42 };
    DrawTextW(dc, g->title, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    wchar_t sub[160];
    _snwprintf(sub, 159, L"%s%s%s", g->installed ? L"Installed" : L"Not installed",
               g->achievements ? L"  ·  Achievements" : L"",
               g->releaseDate[0] ? L"  ·  Epic listed " : L"");
    if (g->releaseDate[0]) wcsncat(sub, g->releaseDate, 159 - wcslen(sub));
    SetTextColor(dc, colMuted);
    SelectObject(dc, fontUI);
    RECT sr = { card.left + 24, card.top + 42, right, card.bottom - 8 };
    DrawTextW(dc, sub, -1, &sr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    RestoreDC(dc, saved);
}

static LRESULT CALLBACK ModernSheetProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
                                        UINT_PTR id, DWORD_PTR data) {
    (void)id; (void)data;
    if (msg == WM_ERASEBKGND) {
        RECT r; GetClientRect(hwnd, &r);
        FillRect((HDC)wp, &r, brushBg);
        HBRUSH sb = CreateSolidBrush(colSurface);
        HPEN sp = CreatePen(PS_SOLID, 1, colBorder);
        HGDIOBJ ob = SelectObject((HDC)wp, sb), op = SelectObject((HDC)wp, sp);
        RoundRect((HDC)wp, r.left, r.top, r.right, r.bottom + 28, 28, 28);
        SelectObject((HDC)wp, ob); SelectObject((HDC)wp, op);
        DeleteObject(sb); DeleteObject(sp);
        return 1;
    }
    if (msg == WM_CTLCOLORSTATIC) {
        SetTextColor((HDC)wp, colText);
        SetBkColor((HDC)wp, colSurface);
        return (LRESULT)brushSurface;
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

static void HideBottomSheet(void) {
    if (hSheet) ShowWindow(hSheet, SW_HIDE);
}

static void LayoutBottomSheet(HWND hwnd) {
    if (!hSheet) return;
    RECT r; GetClientRect(hwnd, &r);
    int sheetH = 168;
    int y = r.bottom - 92 - sheetH;
    if (y < 204) y = 204;
    MoveWindow(hSheet, 12, y, r.right - 24, sheetH, TRUE);
    MoveWindow(hSheetTitle, 16, 10, r.right - 56, 28, TRUE);
    int bw = (r.right - 24 - 32 - 3 * 10) / 4;
    for (int i = 0; i < 8; i++) {
        if (!sheetButtons[i]) continue;
        int col = i % 4, row = i / 4;
        MoveWindow(sheetButtons[i], 16 + col * (bw + 10), 48 + row * 56, bw, 46, TRUE);
    }
}

static void ShowBottomSheet(HWND hwnd) {
    Game *g = SelectedGame();
    if (!g || !hSheet) return;
    wchar_t title[420];
    _snwprintf(title, 419, L"%s  ·  %s", g->title, g->installed ? L"installed" : L"not installed");
    SetWindowTextW(hSheetTitle, title);
    SetWindowTextW(sheetButtons[0], g->installed ? L"Launch" : L"Install");
    EnableWindow(sheetButtons[1], g->installed); /* Update / Repair */
    EnableWindow(sheetButtons[2], g->installed); /* Verify */
    EnableWindow(sheetButtons[4], g->installed); /* Sync saves */
    EnableWindow(sheetButtons[6], g->installed); /* Uninstall */
    LayoutBottomSheet(hwnd);
    ShowWindow(hSheet, SW_SHOW);
    BringWindowToTop(hSheet);
    InvalidateRect(hSheet, NULL, TRUE);
}

static LRESULT CALLBACK ModernListProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
                                       UINT_PTR id, DWORD_PTR data) {
    (void)id; (void)data;
    HWND parent = GetParent(hwnd);
    if (msg == WM_ERASEBKGND) {
        RECT r; GetClientRect(hwnd, &r);
        FillRect((HDC)wp, &r, brushBg);
        return 1;
    }
    if (msg == WM_VSCROLL || msg == WM_MOUSEWHEEL ||
        (msg == WM_KEYDOWN && (wp == VK_UP || wp == VK_DOWN || wp == VK_PRIOR ||
                               wp == VK_NEXT || wp == VK_HOME || wp == VK_END))) {
        /* The listview scroll-blits old pixels and only repaints the newly
           exposed strip; with 88px cards that leaves the previous card
           garbled over the partial top row. Force a full repaint. */
        LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
        InvalidateRect(hwnd, NULL, TRUE);
        return result;
    }
    if (msg == WM_LBUTTONDOWN) {
        LVHITTESTINFO hit; ZeroMemory(&hit, sizeof(hit));
        hit.pt.x = (short)LOWORD(lp); hit.pt.y = (short)HIWORD(lp);
        longPressItem = ListView_HitTest(hwnd, &hit);
        longPressPoint = hit.pt;
        if (longPressItem >= 0) SetTimer(hwnd, IDT_LONG_PRESS, 550, NULL);
    } else if (msg == WM_LBUTTONUP || msg == WM_MOUSELEAVE) {
        KillTimer(hwnd, IDT_LONG_PRESS);
        longPressItem = -1;
    } else if (msg == WM_MOUSEMOVE && longPressItem >= 0) {
        int dx = (short)LOWORD(lp) - longPressPoint.x;
        int dy = (short)HIWORD(lp) - longPressPoint.y;
        if (dx * dx + dy * dy > 144) { /* moved: it is a scroll/drag, not a press */
            KillTimer(hwnd, IDT_LONG_PRESS);
            longPressItem = -1;
        }
    } else if (msg == WM_TIMER && wp == IDT_LONG_PRESS) {
        KillTimer(hwnd, IDT_LONG_PRESS);
        if (longPressItem >= 0) {
            ListView_SetItemState(hwnd, -1, 0, LVIS_SELECTED | LVIS_FOCUSED);
            ListView_SetItemState(hwnd, longPressItem, LVIS_SELECTED | LVIS_FOCUSED,
                                  LVIS_SELECTED | LVIS_FOCUSED);
            UpdatePrimaryButton();
            ShowBottomSheet(parent);
        }
        longPressItem = -1;
        return 0;
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}
#endif

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        DetectTheme();
        fontUI = CreateFontW(-15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        fontTitle = CreateFontW(-15, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
#ifdef WITH_MODERN
        fontModernTitle = CreateFontW(-19, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        fontPill = CreateFontW(-14, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        fontModernLabel = CreateFontW(-13, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        fontModernField = CreateFontW(-16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
#endif
        HFONT font = fontUI;
        wchar_t selfPath[MAX_PATH] = L"", selfDir[MAX_PATH] = L"", defaultExe[MAX_PATH] = L"legendary.exe";
        GetModuleFileNameW(NULL, selfPath, MAX_PATH);
        wcsncpy(selfDir, selfPath, MAX_PATH - 1);
        wchar_t *selfSlash = wcsrchr(selfDir, L'\\');
        if (selfSlash) *selfSlash = 0;
        if (selfDir[0]) {
            const wchar_t *names[] = { L"legendary.exe", L"legendary_windows_x64.exe", L"legendary_windows.exe", L"legendary-win64.exe" };
            _snwprintf(defaultExe, MAX_PATH - 1, L"%s\\legendary.exe", selfDir);
            for (int i = 0; i < 4; i++) {
                wchar_t candidate[MAX_PATH];
                _snwprintf(candidate, MAX_PATH - 1, L"%s\\%s", selfDir, names[i]);
                if (GetFileAttributesW(candidate) != INVALID_FILE_ATTRIBUTES) {
                    wcsncpy(defaultExe, candidate, MAX_PATH - 1);
                    break;
                }
            }
            if (GetFileAttributesW(defaultExe) == INVALID_FILE_ATTRIBUTES) {
                wchar_t pattern[MAX_PATH];
                _snwprintf(pattern, MAX_PATH - 1, L"%s\\legendary*.exe", selfDir);
                WIN32_FIND_DATAW fd;
                HANDLE find = FindFirstFileW(pattern, &fd);
                if (find != INVALID_HANDLE_VALUE) {
                    do {
                        if (_wcsicmp(fd.cFileName, L"LegendaryGUI.exe") != 0 &&
                            _wcsicmp(fd.cFileName, L"LegendaryGUI-Downloader.exe") != 0 &&
                            _wcsicmp(fd.cFileName, L"LegendaryGUI-Modern.exe") != 0) {
                            _snwprintf(defaultExe, MAX_PATH - 1, L"%s\\%s", selfDir, fd.cFileName);
                            break;
                        }
                    } while (FindNextFileW(find, &fd));
                    FindClose(find);
                }
            }
        }
#ifdef WITH_MODERN
        /* Frameless: custom title bar occupies the top MODERN_TITLE_H px;
           header controls sit below it on the same surface. */
        hWinMin = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 46, MODERN_TITLE_H, hwnd, (HMENU)IDC_WIN_MIN, NULL, NULL);
        hWinMax = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 46, MODERN_TITLE_H, hwnd, (HMENU)IDC_WIN_MAX, NULL, NULL);
        hWinClose = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 46, MODERN_TITLE_H, hwnd, (HMENU)IDC_WIN_CLOSE, NULL, NULL);
        SetWindowSubclass(hWinMin, ModernButtonProc, 3, 0);
        SetWindowSubclass(hWinMax, ModernButtonProc, 3, 0);
        SetWindowSubclass(hWinClose, ModernButtonProc, 3, 0);
        {   /* Win11 rounded corners + glass border colour; harmless no-op
               on older Windows (attributes simply rejected). */
            int corner = 2; /* DWMWCP_ROUND */
            DwmSetWindowAttribute(hwnd, 33, &corner, sizeof(corner));
            COLORREF bc = colBorder;
            DwmSetWindowAttribute(hwnd, 34, &bc, sizeof(bc));
        }
        MakeLabel(hwnd, L"LEGENDARY.EXE", 18, 48, 200);
        hExe = MakeEdit(hwnd, defaultExe, 16, 68, 430, IDC_EXE);
        SendMessageW(hExe, EM_SETCUEBANNER, TRUE, (LPARAM)L"Path to legendary.exe");
        wcsncpy(selfDirGlobal, selfDir, MAX_PATH - 1);
        LoadLegendaryBase();
        MakeLabel(hwnd, L"INSTALL GAMES TO", 464, 48, 260);
        wcsncpy(customBase, selfDir[0] ? selfDir : legendaryBase, MAX_PATH - 1);
        hBase = MakeEdit(hwnd, customBase, 462, 68, 260, IDC_BASE);
        SendMessageW(hBase, EM_SETCUEBANNER, TRUE, (LPARAM)L"Install folder");
        /* Switch sits directly under its field so Install games to +
           field + Custom install folder read as one unit. */
        hOverrideBase = CreateWindowW(L"BUTTON", L"Custom install folder", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 462, 116, 280, 38, hwnd, (HMENU)IDC_OVERRIDE_BASE, NULL, NULL);
        SetWindowSubclass(hOverrideBase, ModernButtonProc, 3, 0);
        MakeButton(hwnd, L"Open folder", 734, 67, 160, IDC_FOLDER);
        hSearch = MakeEdit(hwnd, L"", 16, 116, 430, IDC_SEARCH);
        SendMessageW(hSearch, EM_SETCUEBANNER, TRUE, (LPARAM)L"Search games\u2026");
        hInstalledOnly = CreateWindowW(L"BUTTON", L"Installed only", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 16, 162, 190, 38, hwnd, (HMENU)IDC_INSTALLED_ONLY, NULL, NULL);
        hAchievementsOnly = CreateWindowW(L"BUTTON", L"Achievements only", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 216, 162, 230, 38, hwnd, (HMENU)IDC_ACHIEVEMENTS_ONLY, NULL, NULL);
        SetWindowSubclass(hInstalledOnly, ModernButtonProc, 3, 0);
        SetWindowSubclass(hAchievementsOnly, ModernButtonProc, 3, 0);
#else
        MakeLabel(hwnd, L"legendary.exe", 12, 10, 160);
        hExe = MakeEdit(hwnd, defaultExe, 12, 32, 430, IDC_EXE);
        wcsncpy(selfDirGlobal, selfDir, MAX_PATH - 1);
        LoadLegendaryBase();
        MakeLabel(hwnd, L"Install games to", 460, 10, 260);
        wcsncpy(customBase, selfDir[0] ? selfDir : legendaryBase, MAX_PATH - 1);
        hBase = MakeEdit(hwnd, customBase, 460, 32, 260, IDC_BASE);
        hOverrideBase = CreateWindowW(L"BUTTON", L"Custom install folder", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 460, 62, 200, 24, hwnd, (HMENU)IDC_OVERRIDE_BASE, NULL, NULL);
        MakeButton(hwnd, L"Open folder", 732, 28, 160, IDC_FOLDER);
        MakeLabel(hwnd, L"Search", 12, 74, 60);
        hSearch = MakeEdit(hwnd, L"", 76, 70, 366, IDC_SEARCH);
        hInstalledOnly = CreateWindowW(L"BUTTON", L"Installed only", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 12, 104, 125, 24, hwnd, (HMENU)IDC_INSTALLED_ONLY, NULL, NULL);
        hAchievementsOnly = CreateWindowW(L"BUTTON", L"Achievements only", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 142, 104, 150, 24, hwnd, (HMENU)IDC_ACHIEVEMENTS_ONLY, NULL, NULL);
#endif

#ifdef WITH_MODERN
        hList = CreateWindowExW(0, WC_LISTVIEWW, L"", WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | LVS_NOCOLUMNHEADER,
                                16, 204, 900, 320, hwnd, (HMENU)IDC_LIST, NULL, NULL);
#else
        hList = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"", WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                                12, 140, 900, 382, hwnd, (HMENU)IDC_LIST, NULL, NULL);
#endif
        ListView_SetExtendedListViewStyle(hList, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
#ifdef WITH_MODERN
        /* Card rows: a 1x88 image list sets report-view row height. */
        HIMAGELIST rowHeight = ImageList_Create(1, 88, ILC_COLOR32, 1, 1);
        if (rowHeight) ListView_SetImageList(hList, rowHeight, LVSIL_SMALL);
        SetWindowSubclass(hList, ModernListProc, 1, 0);
        ListView_SetBkColor(hList, colBg);
        ListView_SetTextBkColor(hList, colBg);
#else
        ListView_SetBkColor(hList, colSurface);
        ListView_SetTextBkColor(hList, colSurface);
#endif
        ListView_SetTextColor(hList, colText);
        BOOL useDark = darkMode;
        DwmSetWindowAttribute(hwnd, 20, &useDark, sizeof(useDark));
        SetWindowTheme(hList, darkMode ? L"DarkMode_Explorer" : L"Explorer", NULL);
        hHeader = ListView_GetHeader(hList);
        /* Header is custom-drawn (NM_CUSTOMDRAW): DarkMode_ItemsView left
           black text on dark background. Disabling the theme stops the
           control painting its own text under ours. */
        if (hHeader) SetWindowTheme(hHeader, L"", L"");
        LVCOLUMNW col; ZeroMemory(&col, sizeof(col)); col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
        col.fmt = LVCFMT_LEFT;
#ifdef WITH_MODERN
        /* Single full-width column; the card draws everything itself. */
        col.pszText = L""; col.cx = 900; ListView_InsertColumn(hList, 0, &col);
#else
        col.pszText = L"Game"; col.cx = 420; ListView_InsertColumn(hList, 0, &col);
        col.pszText = L"App name"; col.cx = 195; ListView_InsertColumn(hList, 1, &col);
        col.pszText = L"Installed"; col.cx = 110; ListView_InsertColumn(hList, 2, &col);
        col.pszText = L"Achievements"; col.cx = 115; ListView_InsertColumn(hList, 3, &col);
        col.pszText = L"Epic listed"; col.cx = 105; ListView_InsertColumn(hList, 4, &col);
#endif

        hRefresh = MakeButton(hwnd, L"Refresh library", 12, 0, 150, IDC_REFRESH);
        hPrimary = MakeButton(hwnd, L"Install", 172, 0, 150, IDC_PRIMARY);
        MakeButton(hwnd, L"Game \u25BE", 332, 0, 110, IDC_GAME_MENU);
        MakeButton(hwnd, L"Tools \u25BE", 452, 0, 110, IDC_TOOLS_MENU);
        EnableWindow(hPrimary, FALSE);
#ifdef WITH_MODERN
        /* Material bottom sheet: big touch targets for the selected game.
           Game menu button stays as the discoverable route to the same menu. */
        hSheet = CreateWindowW(L"STATIC", L"", WS_CHILD | SS_LEFT, 12, 0, 900, 168, hwnd, NULL, NULL, NULL);
        SetWindowSubclass(hSheet, ModernSheetProc, 4, 0);
        hSheetTitle = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE, 16, 10, 800, 28, hSheet, NULL, NULL, NULL);
        const wchar_t *sheetLabels[8] = { L"Launch", L"Update / Repair", L"Verify files", L"Info",
                                          L"Sync saves...", L"Desktop shortcut", L"Uninstall...", L"Close" };
        const int sheetIds[8] = { IDC_PRIMARY, IDC_UPDATE, IDC_VERIFY, IDC_INFO,
                                  IDC_SYNC_SAVES, IDC_SHORTCUT, IDC_UNINSTALL, IDC_SHEET_CLOSE };
        for (int i = 0; i < 8; i++) {
            sheetButtons[i] = CreateWindowW(L"BUTTON", sheetLabels[i], WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
                                            16, 48, 200, 46, hSheet, (HMENU)(INT_PTR)sheetIds[i], NULL, NULL);
            SetWindowSubclass(sheetButtons[i], ModernButtonProc, 3, 0);
        }
        ShowWindow(hSheet, SW_HIDE);
#endif
        hStatus = MakeLabel(hwnd, L"Ready. Refresh library to load games.", 12, 0, 800);
        HWND children[] = {hExe,hBase,hSearch,hInstalledOnly,hAchievementsOnly,hOverrideBase,hList,hStatus,
            GetDlgItem(hwnd,IDC_FOLDER),GetDlgItem(hwnd,IDC_REFRESH),hPrimary,
            GetDlgItem(hwnd,IDC_GAME_MENU),GetDlgItem(hwnd,IDC_TOOLS_MENU)};
        for (int i = 0; i < (int)(sizeof(children)/sizeof(children[0])); i++) {
            if (children[i]) SendMessageW(children[i], WM_SETFONT, (WPARAM)font, TRUE);
        }
#ifdef WITH_MODERN
        if (fontModernField) {
            SendMessageW(hExe, WM_SETFONT, (WPARAM)fontModernField, TRUE);
            SendMessageW(hBase, WM_SETFONT, (WPARAM)fontModernField, TRUE);
            SendMessageW(hSearch, WM_SETFONT, (WPARAM)fontModernField, TRUE);
        }
        if (hSheetTitle) SendMessageW(hSheetTitle, WM_SETFONT, (WPARAM)fontModernTitle, TRUE);
        for (int i = 0; i < 8; i++)
            if (sheetButtons[i]) SendMessageW(sheetButtons[i], WM_SETFONT, (WPARAM)font, TRUE);
#endif
        Layout(hwnd);
        UpdateOnboarding();
        return 0;
    }
    case WM_SIZE: {
        Layout(hwnd);
        RECT r; GetClientRect(hwnd, &r);
#ifdef WITH_MODERN
        int y = r.bottom - 88, bh = 44;
        int xs[] = {16, 176, 336, 456};
#else
        int y = r.bottom - 82, bh = 34;
        int xs[] = {12, 172, 332, 452};
#endif
        int ids[] = {IDC_REFRESH, IDC_PRIMARY, IDC_GAME_MENU, IDC_TOOLS_MENU};
        for (int i = 0; i < 4; i++) {
            HWND b = GetDlgItem(hwnd, ids[i]);
            RECT br; GetWindowRect(b, &br);
            MoveWindow(b, xs[i], y, br.right - br.left, bh, TRUE);
        }
#ifdef WITH_MODERN
        if (hWinMax) InvalidateRect(hWinMax, NULL, TRUE); /* glyph flips */
#endif
        return 0;
    }
#ifdef WITH_MODERN
    /* --- Frameless Modern window: no Windows frame/title bar. Client
       area fills the window; title bar, drag, resize edges and window
       buttons are ours. WS_THICKFRAME|WS_SYSMENU|min/max boxes stay in
       the style so snap, taskbar and Alt-Tab identity are preserved. --- */
    case WM_NCCALCSIZE: {
        if (wp) {
            NCCALCSIZE_PARAMS *nc = (NCCALCSIZE_PARAMS*)lp;
            if (IsZoomed(hwnd)) {
                /* Maximized frameless windows overhang the work area by
                   the frame thickness; inset so nothing is clipped. */
                int fx = GetSystemMetrics(SM_CXFRAME) + GetSystemMetrics(SM_CXPADDEDBORDER);
                int fy = GetSystemMetrics(SM_CYFRAME) + GetSystemMetrics(SM_CXPADDEDBORDER);
                nc->rgrc[0].left += fx; nc->rgrc[0].right -= fx;
                nc->rgrc[0].top += fy; nc->rgrc[0].bottom -= fy;
            }
            return 0;
        }
        break;
    }
    case WM_NCHITTEST: {
        POINT pt = { (short)LOWORD(lp), (short)HIWORD(lp) };
        RECT wr; GetWindowRect(hwnd, &wr);
        int x = pt.x - wr.left, y = pt.y - wr.top;
        int w = wr.right - wr.left, h = wr.bottom - wr.top;
        if (!IsZoomed(hwnd)) {
            const int edge = 8, corner = 18;
            BOOL l = x < edge, rgt = x >= w - edge, t = y < edge, b = y >= h - edge;
            if (t && x < corner) return HTTOPLEFT;
            if (t && x >= w - corner) return HTTOPRIGHT;
            if (b && x < corner) return HTBOTTOMLEFT;
            if (b && x >= w - corner) return HTBOTTOMRIGHT;
            if (l) return HTLEFT;
            if (rgt) return HTRIGHT;
            if (t) return HTTOP;
            if (b) return HTBOTTOM;
        }
        if (y < MODERN_TITLE_H && x < w - 138) return HTCAPTION;
        return HTCLIENT;
    }
    case WM_NCPAINT:
        return 0;
    case WM_NCACTIVATE:
        return TRUE;
    case WM_GETMINMAXINFO: {
        MINMAXINFO *mm = (MINMAXINFO*)lp;
        mm->ptMinTrackSize.x = 940;
        mm->ptMinTrackSize.y = 520;
        return 0;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT r; GetClientRect(hwnd, &r);
        /* glass title band + hairline, integrated with header surface */
        RECT band = {0, 0, r.right, MODERN_TITLE_H};
        COLORREF bandCol = darkMode ? RGB(24,27,38) : RGB(248,249,252);
        HBRUSH bb = CreateSolidBrush(bandCol);
        FillRect(dc, &band, bb); DeleteObject(bb);
        HPEN hair = CreatePen(PS_SOLID, 1, colBorder);
        HGDIOBJ op = SelectObject(dc, hair);
        MoveToEx(dc, 0, MODERN_TITLE_H - 1, NULL); LineTo(dc, r.right, MODERN_TITLE_H - 1);
        if (!IsZoomed(hwnd)) { /* material border edge */
            HGDIOBJ ob = SelectObject(dc, GetStockObject(NULL_BRUSH));
            Rectangle(dc, 0, 0, r.right, r.bottom);
            SelectObject(dc, ob);
        }
        SelectObject(dc, op); DeleteObject(hair);
        HICON icon = LoadIconW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(1));
        if (icon) DrawIconEx(dc, 14, (MODERN_TITLE_H - 20) / 2, icon, 20, 20, 0, NULL, DI_NORMAL);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, colText);
        SelectObject(dc, fontTitle);
        RECT tr = {44, 0, r.right - 146, MODERN_TITLE_H};
        DrawTextW(dc, L"Legendary GUI v" LGUI_VERSION L" (Modern)", -1, &tr,
                  DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        EndPaint(hwnd, &ps);
        return 0;
    }
#endif

    case WM_ERASEBKGND: {
        RECT r; GetClientRect(hwnd, &r);
#ifdef WITH_MODERN
        /* Solid Modern background. The old gradient + glow ellipse sat
           behind the header controls and mismatched every label/checkbox
           background, leaving beige rectangles and a pale blob top-right. */
        FillRect((HDC)wp, &r, brushBg);
#else
        FillRect((HDC)wp, &r, brushBg);
#endif
        return 1;
    }
    case WM_CTLCOLORSTATIC: {
        HDC dc = (HDC)wp;
#ifdef WITH_MODERN
        SetTextColor(dc, ((HWND)lp == hSheetTitle) ? colText : colMuted);
#else
        SetTextColor(dc, colMuted);
#endif
        SetBkColor(dc, colBg);
        return (LRESULT)brushBg;
    }
    case WM_CTLCOLOREDIT: {
        HDC dc = (HDC)wp;
#ifdef WITH_MODERN
        SetTextColor(dc, IsWindowEnabled((HWND)lp) ? colText : colMuted);
        SetBkColor(dc, colField);
        return (LRESULT)brushField;
#else
        SetTextColor(dc, colText);
        SetBkColor(dc, colSurface);
        return (LRESULT)brushSurface;
#endif
    }
    case WM_DRAWITEM: {
        DRAWITEMSTRUCT *di = (DRAWITEMSTRUCT*)lp;
        if (di->CtlType == ODT_BUTTON) {
            wchar_t text[128]; GetWindowTextW(di->hwndItem, text, 128);
#ifdef WITH_MODERN
            if (di->CtlID == IDC_WIN_MIN || di->CtlID == IDC_WIN_MAX || di->CtlID == IDC_WIN_CLOSE) {
                DrawModernWindowButton(di);
                return TRUE;
            }
#endif
            if (di->CtlID == IDC_INSTALLED_ONLY || di->CtlID == IDC_ACHIEVEMENTS_ONLY || di->CtlID == IDC_OVERRIDE_BASE) {
                BOOL checked = (di->CtlID == IDC_INSTALLED_ONLY) ? installedOnlyState : (di->CtlID == IDC_ACHIEVEMENTS_ONLY) ? achievementsOnlyState : overrideBaseState;
#ifdef WITH_MODERN
                DrawModernSwitch(di, text, checked);
                return TRUE;
#endif
                FillRect(di->hDC, &di->rcItem, brushBg);
                RECT box = {di->rcItem.left+2, di->rcItem.top+4, di->rcItem.left+22, di->rcItem.top+24};
                HBRUSH bb = CreateSolidBrush(checked ? colAccent : colSurface);
                HPEN bp = CreatePen(PS_SOLID,1,colBorder);
                SelectObject(di->hDC,bb); SelectObject(di->hDC,bp);
                RoundRect(di->hDC,box.left,box.top,box.right,box.bottom,6,6);
                DeleteObject(bb); DeleteObject(bp);
                if (checked) {
                    HPEN tick = CreatePen(PS_SOLID,3,RGB(24,20,8)); SelectObject(di->hDC,tick);
                    MoveToEx(di->hDC,box.left+5,box.top+11,NULL); LineTo(di->hDC,box.left+9,box.top+16); LineTo(di->hDC,box.left+16,box.top+5);
                    DeleteObject(tick);
                }
                SetBkMode(di->hDC,TRANSPARENT); SetTextColor(di->hDC,colText); SelectObject(di->hDC,fontUI);
                RECT tr = di->rcItem; tr.left += 30;
                DrawTextW(di->hDC,text,-1,&tr,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
                return TRUE;
            }
            BOOL primary = (di->CtlID == IDC_PRIMARY || di->CtlID == IDC_REFRESH);
            COLORREF bg = primary ? colAccent : colSurface;
            COLORREF fg = primary ? RGB(24,20,8) : colText;
#ifdef WITH_MODERN
            if (modernHover == di->hwndItem && !(di->itemState & ODS_DISABLED))
                bg = BlendColor(bg, primary ? RGB(255,255,255) : colAccent, primary ? 14 : 10);
#endif
            if (di->itemState & ODS_SELECTED) bg = primary ? RGB(255,205,82) : colBorder;
            if (di->itemState & ODS_DISABLED) { bg = colSurface; fg = colMuted; }
            FillRect(di->hDC, &di->rcItem, brushBg);
            HBRUSH brush = CreateSolidBrush(bg);
            HPEN pen = CreatePen(PS_SOLID, 1, bg);
            HGDIOBJ oldBrush = SelectObject(di->hDC, brush);
            HGDIOBJ oldPen = SelectObject(di->hDC, pen);
#ifdef WITH_MODERN
            {
                HPEN border = CreatePen(PS_SOLID, 1, primary ? bg : colBorder);
                SelectObject(di->hDC, border);
                RoundRect(di->hDC, di->rcItem.left, di->rcItem.top, di->rcItem.right, di->rcItem.bottom, 34, 34);
                DeleteObject(border);
            }
#else
            Rectangle(di->hDC, di->rcItem.left, di->rcItem.top, di->rcItem.right, di->rcItem.bottom);
#endif
            SelectObject(di->hDC, oldBrush); SelectObject(di->hDC, oldPen);
            DeleteObject(brush); DeleteObject(pen);
            SetBkMode(di->hDC, TRANSPARENT);
            SetTextColor(di->hDC, fg);
            SelectObject(di->hDC, fontTitle);
            DrawTextW(di->hDC, text, -1, &di->rcItem, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
#ifdef WITH_MODERN
            if ((di->itemState & ODS_FOCUS) && !(di->itemState & ODS_DISABLED)) {
                HPEN fp = CreatePen(PS_SOLID, 2, colAccent);
                HGDIOBJ ofp = SelectObject(di->hDC, fp);
                HGDIOBJ ofb = SelectObject(di->hDC, GetStockObject(NULL_BRUSH));
                RECT fr = di->rcItem; InflateRect(&fr, -2, -2);
                RoundRect(di->hDC, fr.left, fr.top, fr.right, fr.bottom, 40, 40);
                SelectObject(di->hDC, ofp); SelectObject(di->hDC, ofb);
                DeleteObject(fp);
            }
#endif
            return TRUE;
        }
        return FALSE;
    }
    case WM_SETTINGCHANGE:
        ApplyTheme(hwnd, themeOverride);
        return 0;
    case WM_COMMAND: {
        int id = LOWORD(wp);
        if (id == IDC_SEARCH && HIWORD(wp) == EN_CHANGE) RenderList();
        else if (id == IDC_EXE && HIWORD(wp) == EN_CHANGE) { if (onboardState == 2) onboardState = 0; UpdateOnboarding(); }
        else if (id == IDC_INSTALLED_ONLY) { installedOnlyState = !installedOnlyState; InvalidateRect(hInstalledOnly,NULL,TRUE); RenderList(); }
        else if (id == IDC_ACHIEVEMENTS_ONLY) { achievementsOnlyState = !achievementsOnlyState; InvalidateRect(hAchievementsOnly,NULL,TRUE); RenderList(); }
        else if (id == IDC_OVERRIDE_BASE) {
            if (overrideBaseState) {
                /* Unchecking: keep the typed path, show placeholder. */
                GetWindowTextW(hBase, customBase, MAX_PATH);
                overrideBaseState = FALSE;
                SetWindowTextW(hBase, L"Default install location");
                EnableWindow(hBase, FALSE);
            } else {
                overrideBaseState = TRUE;
                SetWindowTextW(hBase, customBase[0] ? customBase : selfDirGlobal);
                EnableWindow(hBase, TRUE);
            }
            InvalidateRect(hOverrideBase,NULL,TRUE);
#ifdef WITH_MODERN
            RedrawWindow(hBase, NULL, NULL, RDW_FRAME | RDW_INVALIDATE | RDW_ERASE);
#endif
        }
        else if (id == IDC_REFRESH) {
            if (!LegendaryExeExists()) {
#ifdef WITH_DOWNLOADER
                DownloadLegendary(hwnd);
#else
                MessageBoxW(hwnd, L"Legendary itself is required and was not found at the path above.\n\nDownload legendary_windows_x64.exe from github.com/legendary-gl/legendary/releases, put it in the same folder as LegendaryGUI (or edit the legendary.exe path above to point at it), then click Refresh library.\n\nThis offline variant has no download code; the Downloader variant can fetch Legendary for you.", L"Get Legendary", MB_OK | MB_ICONINFORMATION);
                UpdateOnboarding();
#endif
            } else if (onboardState == 2) {
                RunConsole(hwnd, L"Legendary Auth", L"auth", TRUE, TRUE);
            } else RefreshLibrary(hwnd);
        }
        else if (id == IDC_PRIMARY) { Game *g = SelectedGame(); if (g) RunForSelected(hwnd, g->installed ? IDC_LAUNCH : IDC_INSTALL); }
#ifdef WITH_MODERN
        else if (id == IDC_WIN_MIN) ShowWindow(hwnd, SW_MINIMIZE);
        else if (id == IDC_WIN_MAX) ShowWindow(hwnd, IsZoomed(hwnd) ? SW_RESTORE : SW_MAXIMIZE);
        else if (id == IDC_WIN_CLOSE) PostMessageW(hwnd, WM_CLOSE, 0, 0);
#endif
#ifdef WITH_MODERN
        else if (id == IDC_SHEET_CLOSE) HideBottomSheet();
#endif
        else if (id == IDC_GAME_MENU) ShowGameMenu(hwnd);
        else if (id == IDC_TOOLS_MENU) ShowToolsMenu(hwnd);
        else if (id == IDC_AUTH) RunConsole(hwnd, L"Legendary Auth", L"auth", TRUE, TRUE);
        else if (id == IDC_FORCE_REFRESH) RunConsole(hwnd, L"Force refresh metadata", L"list --force-refresh", TRUE, FALSE);
        else if (id == IDC_FOLDER) {
            wchar_t base[MAX_PATH]; EffectiveBase(base, MAX_PATH);
            if (overrideBaseState) CreateDirectoryW(base, NULL);
            ShellExecuteW(NULL, L"open", base, NULL, NULL, SW_SHOWNORMAL);
        }
        else if (id == IDC_SHORTCUT) CreateShortcutForSelected(hwnd);
#ifdef WITH_DOWNLOADER
        else if (id == IDC_DOWNLOAD_LEGENDARY) DownloadLegendary(hwnd);
        else if (id == IDC_SELF_UPDATE) SelfUpdate(hwnd);
#endif
        else if (id == IDC_INSTALL || id == IDC_LAUNCH || id == IDC_UPDATE || id == IDC_UNINSTALL ||
                 id == IDC_VERIFY || id == IDC_INFO || id == IDC_MOVE || id == IDC_IMPORT ||
                 id == IDC_SYNC_SAVES || id == IDC_SYNC_SAVES_UPLOAD || id == IDC_SYNC_SAVES_DOWNLOAD)
            RunForSelected(hwnd, id);
        return 0;
    }
    case WM_NOTIFY: {
        NMHDR *nm = (NMHDR*)lp;
        if (hHeader && nm->hwndFrom == hHeader && nm->code == NM_CUSTOMDRAW) {
            NMCUSTOMDRAW *cd = (NMCUSTOMDRAW*)lp;
            if (cd->dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
            if (cd->dwDrawStage == CDDS_ITEMPREPAINT) {
                int colIdx = (int)cd->dwItemSpec;
                wchar_t text[64] = L"";
                HDITEMW hdi; ZeroMemory(&hdi, sizeof(hdi));
                hdi.mask = HDI_TEXT; hdi.pszText = text; hdi.cchTextMax = 64;
                Header_GetItem(hHeader, colIdx, &hdi);
                BOOL pressed = (cd->uItemState & CDIS_SELECTED) != 0;
                HBRUSH bg = CreateSolidBrush(pressed ? colBorder : colSurface);
                FillRect(cd->hdc, &cd->rc, bg);
                DeleteObject(bg);
                HPEN pen = CreatePen(PS_SOLID, 1, colBorder);
                HGDIOBJ oldPen = SelectObject(cd->hdc, pen);
                MoveToEx(cd->hdc, cd->rc.right - 1, cd->rc.top, NULL);
                LineTo(cd->hdc, cd->rc.right - 1, cd->rc.bottom);
                MoveToEx(cd->hdc, cd->rc.left, cd->rc.bottom - 1, NULL);
                LineTo(cd->hdc, cd->rc.right, cd->rc.bottom - 1);
                SelectObject(cd->hdc, oldPen);
                DeleteObject(pen);
                RECT tr = cd->rc; tr.left += 8; tr.right -= 18;
                SetBkMode(cd->hdc, TRANSPARENT);
                SetTextColor(cd->hdc, colText);
                SelectObject(cd->hdc, fontTitle);
                DrawTextW(cd->hdc, text, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                if (colIdx == sortColumn) {
                    int cx = cd->rc.right - 11, cy = (cd->rc.top + cd->rc.bottom) / 2;
                    POINT tri[3];
                    if (sortAscending) { tri[0]=(POINT){cx-4,cy+2}; tri[1]=(POINT){cx+4,cy+2}; tri[2]=(POINT){cx,cy-3}; }
                    else { tri[0]=(POINT){cx-4,cy-2}; tri[1]=(POINT){cx+4,cy-2}; tri[2]=(POINT){cx,cy+3}; }
                    HBRUSH ab = CreateSolidBrush(colAccent);
                    HPEN ap = CreatePen(PS_SOLID, 1, colAccent);
                    HGDIOBJ ob = SelectObject(cd->hdc, ab);
                    HGDIOBJ op = SelectObject(cd->hdc, ap);
                    Polygon(cd->hdc, tri, 3);
                    SelectObject(cd->hdc, ob); SelectObject(cd->hdc, op);
                    DeleteObject(ab); DeleteObject(ap);
                }
                return CDRF_SKIPDEFAULT;
            }
            return CDRF_DODEFAULT;
        }
        if (nm->idFrom == IDC_LIST && nm->code == NM_CUSTOMDRAW) {
#ifdef WITH_MODERN
            NMLVCUSTOMDRAW *cd = (NMLVCUSTOMDRAW*)lp;
            if (cd->nmcd.dwDrawStage == CDDS_PREPAINT)
                return CDRF_NOTIFYITEMDRAW;
            if (cd->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) {
                int idx = (int)cd->nmcd.lItemlParam;
                if (idx < 0 || idx >= gameCount) return CDRF_DODEFAULT;
                BOOL selected = (ListView_GetItemState(hList, (int)cd->nmcd.dwItemSpec, LVIS_SELECTED) & LVIS_SELECTED) != 0;
                /* True item bounds, not nmcd.rc (which can be the invalid
                   strip only after a scroll-blit). */
                RECT row;
                if (!ListView_GetItemRect(hList, (int)cd->nmcd.dwItemSpec, &row, LVIR_BOUNDS))
                    row = cd->nmcd.rc;
                RECT client; GetClientRect(hList, &client);
                row.left = client.left; row.right = client.right;
                if (row.bottom > client.top && row.top < client.bottom)
                    DrawModernCard(cd->nmcd.hdc, row, &games[idx], selected);
                return CDRF_SKIPDEFAULT;
            }
            return CDRF_DODEFAULT;
#else
            NMLVCUSTOMDRAW *cd = (NMLVCUSTOMDRAW*)lp;
            if (cd->nmcd.dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
            if (cd->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) {
                BOOL selected = (ListView_GetItemState(hList, (int)cd->nmcd.dwItemSpec, LVIS_SELECTED) & LVIS_SELECTED) != 0;
                cd->clrTextBk = selected ? (darkMode ? RGB(58,52,34) : RGB(255,238,196)) : colSurface;
                cd->clrText = colText;
                return CDRF_NEWFONT;
            }
            return CDRF_DODEFAULT;
#endif
        }
        if (nm->idFrom == IDC_LIST && nm->code == LVN_ITEMCHANGED) UpdatePrimaryButton();
        if (nm->idFrom == IDC_LIST && nm->code == LVN_COLUMNCLICK) {
            NMLISTVIEW *lv = (NMLISTVIEW*)lp;
            if (lv->iSubItem == sortColumn) sortAscending = !sortAscending;
            else {
                sortColumn = lv->iSubItem;
                sortAscending = (sortColumn <= 1); /* text A-Z; flags/date newest/yes first */
            }
            SortGames();
            RenderList();
            if (hHeader) InvalidateRect(hHeader, NULL, TRUE);
        }
        /* Double-click / double-tap: launch if installed, install otherwise. */
        if (nm->idFrom == IDC_LIST && nm->code == NM_DBLCLK) {
            Game *g = SelectedGame();
            if (g) RunForSelected(hwnd, g->installed ? IDC_LAUNCH : IDC_INSTALL);
        }
        return 0;
    }
    case WM_APP_CONSOLE_DONE: {
        ConsoleWait *wait = (ConsoleWait*)lp;
        DWORD exitCode = (DWORD)wp;
        wchar_t status[700];
        if (exitCode == 0) {
            _snwprintf(status, 699, L"Done: %s", wait->title);
            SetStatus(status);
        } else {
            _snwprintf(status, 699, L"Failed (exit code %lu): %s", (unsigned long)exitCode, wait->title);
            SetStatus(status);
            MessageBoxW(hwnd, status, L"Legendary GUI", MB_OK | MB_ICONERROR);
        }
        BOOL refresh = wait->refreshAfter;
        free(wait);
        if (refresh) RefreshLibrary(hwnd);
        return 0;
    }
    case WM_CONTEXTMENU: {
        if ((HWND)wp != hList) break;
        int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
        if (x == -1 && y == -1) {
            RECT r; GetWindowRect(hList, &r);
            x = r.left + 40; y = r.top + 40;
        } else {
            POINT pt = { x, y };
            ScreenToClient(hList, &pt);
            LVHITTESTINFO hit; ZeroMemory(&hit, sizeof(hit));
            hit.pt = pt;
            int item = ListView_HitTest(hList, &hit);
            if (item >= 0) {
                ListView_SetItemState(hList, -1, 0, LVIS_SELECTED | LVIS_FOCUSED);
                ListView_SetItemState(hList, item, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
            }
        }
#ifdef WITH_MODERN
        (void)x; (void)y;
        ShowBottomSheet(hwnd);
        return 0;
#else
        HMENU menu = CreatePopupMenu();
        BuildGameMenu(menu);
        int cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN, x, y, 0, hwnd, NULL);
        DestroyMenu(menu);
        DispatchMenuCmd(hwnd, cmd);
#endif
        return 0;
    }
    case WM_DESTROY:
        free(games);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, LPWSTR cmd, int show) {
    (void)prev; (void)cmd;
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_LISTVIEW_CLASSES };
    InitCommonControlsEx(&icc);
    WNDCLASSW wc; ZeroMemory(&wc, sizeof(wc));
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = inst;
    wc.lpszClassName = L"LegendaryGUI";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = NULL;
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
    RegisterClassW(&wc);
    wchar_t selfPath[MAX_PATH] = L"", oldPath[MAX_PATH] = L"";
    GetModuleFileNameW(NULL, selfPath, MAX_PATH);
    _snwprintf(oldPath, MAX_PATH - 1, L"%s.old", selfPath);
    for (int i = 0; i < 10 && GetFileAttributesW(oldPath) != INVALID_FILE_ATTRIBUTES; i++) {
        if (DeleteFileW(oldPath)) break;
        Sleep(200);
    }
    /* Default size: 1020x620 logical, wide enough for all five columns
       (945px total) without horizontal scrolling, but capped at 80% of
       the work area so it never dominates small screens (e.g. ROG Ally
       1600x900). Scaled by system DPI (manifest is PerMonitorV2),
       centered. Stateless: no saved position/size. */
    RECT work = {0, 0, 1920, 1080};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    int workW = work.right - work.left, workH = work.bottom - work.top;
    HDC screen = GetDC(NULL);
    int dpi = screen ? GetDeviceCaps(screen, LOGPIXELSX) : 96;
    if (screen) ReleaseDC(NULL, screen);
    if (dpi <= 0) dpi = 96;
    int winW = 1020 * dpi / 96, winH = 620 * dpi / 96;
    if (winW > workW * 4 / 5) winW = workW * 4 / 5;
    if (winH > workH * 4 / 5) winH = workH * 4 / 5;
    int winX = work.left + (workW - winW) / 2;
    int winY = work.top + (workH - winH) / 2;
#ifdef WITH_MODERN
    /* Frameless Material/glass window: no Windows frame or title bar.
       THICKFRAME+SYSMENU+min/max boxes keep resize, snap, taskbar and
       Alt-Tab; WM_NCCALCSIZE removes the frame itself. */
    HWND hwnd = CreateWindowExW(WS_EX_APPWINDOW, L"LegendaryGUI",
                              L"Legendary GUI v" LGUI_VERSION L" (Modern)",
                              WS_POPUP | WS_THICKFRAME | WS_SYSMENU |
                              WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_CLIPCHILDREN,
                              winX, winY, winW, winH, NULL, NULL, inst, NULL);
#else
    HWND hwnd = CreateWindowW(L"LegendaryGUI",
#ifdef WITH_DOWNLOADER
                              L"Legendary GUI v" LGUI_VERSION L" (Downloader)",
#else
                              L"Legendary GUI v" LGUI_VERSION,
#endif
                              WS_OVERLAPPEDWINDOW,
                              winX, winY, winW, winH, NULL, NULL, inst, NULL);
#endif
    /* SW_SHOWNORMAL, not the passed show command: a shortcut set to
       run maximized must not override the apt default size. */
    (void)show;
    ShowWindow(hwnd, SW_SHOWNORMAL);
    UpdateWindow(hwnd);
    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
