#pragma once

typedef struct { char name[MOD_NAME_MAX]; int ticked; } LeftOutMod;
static LeftOutMod *leftOutMods;
static int leftOutModCount, leftOutCapacity;
static char gameUserFolder[MAX_PATH];

// ---- Which mods ---------------------------------------------------------------------------------
static int isLeftOutMod(const char *name) {
    for (int i = 0; i < leftOutModCount; i++)
        if (!strcmp(leftOutMods[i].name, name)) return 1;
    return 0;
}

static int isLeftOutFile(const char *file) {
    char name[MOD_NAME_MAX];
    size_t length = strlen(file), suffix = sizeof MOD_FILE_SUFFIX - 1;
    if (length <= suffix || length - suffix >= sizeof name || _stricmp(file + length - suffix, MOD_FILE_SUFFIX)) return 0;
    snprintf(name, sizeof name, "%.*s", (int)(length - suffix), file);
    return isLeftOutMod(name);
}

static void findModsNeedingCoe5se(const char *root, const unsigned char *config, size_t configSize, int *files) {
    char pattern[MAX_PATH], dir[MAX_PATH], path[MAX_PATH], word[64];
    WIN32_FIND_DATAA folder, file;
    if (!buildPath(pattern, sizeof pattern, __func__, "%s" PATH_SEP "*", root)) return;
    HANDLE folders = FindFirstFileA(pattern, &folder);
    if (folders == INVALID_HANDLE_VALUE) return;
    do {
        if (!(folder.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || folder.cFileName[0] == '.') continue;
        if (!buildPath(dir, sizeof dir, __func__, "%s" PATH_SEP "%s", root, folder.cFileName) ||
            !buildPath(pattern, sizeof pattern, __func__, "%s" PATH_SEP "*" MOD_FILE_SUFFIX, dir)) continue;
        HANDLE found = FindFirstFileA(pattern, &file);
        if (found == INVALID_HANDLE_VALUE) continue;
        do {
            size_t length = strlen(file.cFileName), suffix = sizeof MOD_FILE_SUFFIX - 1;
            if (length <= suffix || length - suffix >= MOD_NAME_MAX || isLeftOutFile(file.cFileName)) continue;
            if (!buildPath(path, sizeof path, __func__, "%s" PATH_SEP "%s", dir, file.cFileName)) continue;
            if (!c5mFileNeedsCoe5se(path, (*files)++, word, sizeof word)) continue;
            if (!growList((void **)&leftOutMods, &leftOutCapacity, leftOutModCount + 1, sizeof *leftOutMods)) {
                writeLogError("mod_not_left_out", "reason=out_of_memory file=%s", file.cFileName);
                continue;
            }
            LeftOutMod *m = &leftOutMods[leftOutModCount++];
            snprintf(m->name, sizeof m->name, "%.*s", (int)(length - suffix), file.cFileName);
            m->ticked = configDataHasModName(config, configSize, m->name);
            writeLog("mod_needs_coe5se", "mod=%s enabled=%d word=%s", m->name, m->ticked, word);
        } while (FindNextFileA(found, &file));
        FindClose(found);
    } while (FindNextFileA(folders, &folder));
    FindClose(folders);
}

static void listModsNeedingCoe5se(void) {
    static unsigned char config[CONFIG_MAX];
    char path[MAX_PATH];
    const char *reason;
    int files = 0;
    if (!findGameUserDir(gameUserFolder, sizeof gameUserFolder, &reason)) snprintf(gameUserFolder, sizeof gameUserFolder, "%s", userDir());
    size_t size = 0;
    if (buildPath(path, sizeof path, __func__, "%s" PATH_SEP CONFIG_FILE, gameUserFolder) && officialReadFile(path, config, sizeof config, &size)) size = 0;
    leftOutModCount = 0;
    if (buildPath(path, sizeof path, __func__, "%s" PATH_SEP "mods", gameUserFolder)) findModsNeedingCoe5se(path, config, size, &files);
    char game[MAX_PATH];
    GetModuleFileNameA(NULL, game, sizeof game);
    char *slash = strrchr(game, PATH_SEP[0]);
    if (slash) *slash = '\0';
    if (slash && findWorkshopRoot(game, path, sizeof path)) findModsNeedingCoe5se(path, config, size, &files);
    writeLog("mods_needing_coe5se", "count=%d mods_read=%d", leftOutModCount, files);
}

// ---- What a load does to CoE5SE's tick ----------------------------------------------------------
#define SAVE_HEAD_MAX 0x10000
#define SAVE_SIZE_MIN 0x10000
static int loadTookCoe5seOff;

static int saveNamesCoe5se(const unsigned char *head, size_t size) {
    static const unsigned char LIST[] = {0x2c, 0x22, 0, 0};
    size_t at = 8;
    while (at + sizeof LIST <= size && memcmp(head + at, LIST, sizeof LIST)) at++;
    for (at += sizeof LIST; at < size && head[at] != CONFIG_KEY;) {
        char name[MOD_NAME_MAX];
        size_t n = 0;
        while (at < size && head[at] != CONFIG_KEY && n + 1 < sizeof name) name[n++] = (char)(head[at++] ^ CONFIG_KEY);
        if (at >= size || head[at] != CONFIG_KEY) return 0;
        name[n] = '\0';
        if (!strcmp(name, COE5SE_MOD)) return 1;
        at += 1 + 4;
    }
    return 0;
}

static int isInSavesFolder(const char *path) {
    size_t end = strlen(path);
    while (end && !strchr("/\\", path[end - 1])) end--;
    return end >= 7 && !_strnicmp(path + end - 6, "saves", 5) && strchr("/\\", path[end - 7]);
}

static const void *openedSave;
static int openedSaveNamesCoe5se, openedSaveFormat;

static int isSaveFile(const char *path, int magic) {
    return magic == SAVE_MAGIC_GAME || isInSavesFolder(path);
}

static void noteSaveOpened(const void *file, const unsigned char *head, size_t size) {
    openedSave = file;
    openedSaveNamesCoe5se = saveNamesCoe5se(head, size);
    openedSaveFormat = size >= 4 && (int)readLittleEndian32(head) == SAVE_MAGIC_GAME;
}

static void noteSaveClosed(const void *file, long long at, long long size) {
    if (!openedSave || file != openedSave) return;
    openedSave = NULL;
    if (size < SAVE_SIZE_MIN || at <= size / 2) return;
    loadTookCoe5seOff = !openedSaveNamesCoe5se;
    writeLog("game_loaded_save", "names_coe5se=%d known_format=%d", openedSaveNamesCoe5se, openedSaveFormat);
}

// ---- The game's write of coe5config -------------------------------------------------------------
static size_t findConfigListEnd(const unsigned char *data, size_t size) {
    static const unsigned char TAIL[] = {CONFIG_KEY, 0, 0, 0, 0, 0xcd, 0x02, 0, 0};
    size_t found = 0;
    for (size_t at = 4; at + sizeof TAIL <= size; at++) {
        if (memcmp(data + at, TAIL, sizeof TAIL)) continue;
        if (found) return 0;
        found = at;
    }
    return found;
}

static int addConfigTick(unsigned char *data, size_t *size, size_t cap, size_t *end, const char *name) {
    size_t length = strlen(name) + 1;
    if (*size + length > cap) return 0;
    memmove(data + *end + length, data + *end, *size - *end);
    for (size_t i = 0; i + 1 < length; i++) data[*end + i] = (unsigned char)name[i] ^ CONFIG_KEY;
    data[*end + length - 1] = CONFIG_KEY;
    *size += length, *end += length;
    return 1;
}

static struct { unsigned char data[CONFIG_MAX]; size_t size; int waiting; } heldUntick;
static char gameConfigPath[MAX_PATH];

static const char *keepLeftOutTicks(const unsigned char *before, size_t beforeSize, unsigned char *data, size_t *size, size_t cap, int *kept) {
    size_t end = findConfigListEnd(data, *size);
    *kept = 0;
    heldUntick.waiting = 0;
    if (!end && !findConfigListEnd(before, beforeSize)) return *kept = -1, NULL;
    if (!end) return "list_not_found";
    int emptied = data[end - 1] != CONFIG_KEY, coe5seOn = configDataHasModName(data, *size, COE5SE_MOD);
    if (coe5seOn) loadTookCoe5seOff = 0;
    for (int i = 0; i < leftOutModCount; i++) {
        const char *name = leftOutMods[i].name;
        if (!configDataHasModName(before, beforeSize, name) || configDataHasModName(data, *size, name)) continue;
        if (!addConfigTick(data, size, cap, &end, name)) return "config_too_big";
        ++*kept;
    }
    if (coe5seOn || !configDataHasModName(before, beforeSize, COE5SE_MOD)) return NULL;
    if (!emptied && !loadTookCoe5seOff) return NULL;
    memcpy(heldUntick.data, data, *size);
    heldUntick.size = *size;
    if (!addConfigTick(data, size, cap, &end, COE5SE_MOD)) return "config_too_big";
    heldUntick.waiting = !loadTookCoe5seOff;
    ++*kept;
    return NULL;
}

static void finishGameConfigWrite(int closed) {
    static unsigned char before[CONFIG_MAX], data[CONFIG_MAX];
    const char *path = gameConfigPath;
    char fresh[MAX_PATH];
    size_t beforeSize = 0, size = 0;
    int kept = 0;
    if (!buildPath(fresh, sizeof fresh, __func__, "%s.new", path)) return;
    const char *reason = closed ? officialReadFile(fresh, data, sizeof data, &size) : "config_write_failed";
    if (!reason && (reason = officialReadFile(path, before, sizeof before, &beforeSize)) && !strcmp(reason, "config_missing")) reason = NULL, beforeSize = 0;
    if (!reason) reason = keepLeftOutTicks(before, beforeSize, data, &size, sizeof data, &kept);
    if (!reason) reason = officialReplaceFile(path, data, size);
    if (reason) {
        remove(fresh);
        heldUntick.waiting = 0;
        writeLogError("coe5config_kept_as_it_was", "reason=%s", reason);
        return;
    }
    writeLog("coe5config_written", "ticks_kept=%d coe5se_untick_held=%d list_found=%d", kept < 0 ? 0 : kept, heldUntick.waiting, kept >= 0);
}

static void finishHeldUntick(void) {
    heldUntick.waiting = 0;
    const char *reason = officialReplaceFile(gameConfigPath, heldUntick.data, heldUntick.size);
    writeResultLog(!reason, "coe5se_untick_written", "ok=%d%s%s", !reason, reason ? " reason=" : "", reason ? reason : "");
}

// ---- The game's imports -------------------------------------------------------------------------
static int leftOutHidden;

static void noteGameListing(const char *path) {
    size_t length = strlen(path);
    while (length && strchr("*/\\", path[length - 1])) length--;
    if (length >= 5 && !_strnicmp(path + length - 4, "mods", 4) && strchr("/\\", path[length - 5])) leftOutHidden = 1;
}

static int isConfigPath(const char *path) {
    size_t length = strlen(path), name = sizeof CONFIG_FILE - 1;
    return length > name && !_stricmp(path + length - name, CONFIG_FILE) && strchr("/\\", path[length - name - 1]);
}

static void (WINAPI *nextGlClear)(unsigned int mask);
static void WINAPI leftOutGlClear(unsigned int mask) {
    if (heldUntick.waiting) finishHeldUntick();
    nextGlClear(mask);
}

// @platform-split game_imports: Windows hooks FindFirstFileExW, FindNextFileW, CreateFileW and CloseHandle, Mac opendir, readdir, fopen and fclose
#ifdef __APPLE__
static DIR *(*nextOpendir)(const char *path);
static struct dirent *(*nextReaddir)(DIR *dir);
static FILE *(*nextFopen)(const char *path, const char *mode);
static int (*nextFclose)(FILE *file);
static FILE *gameConfigFile;

static DIR *leftOutOpendir(const char *path) {
    noteGameListing(path);
    return nextOpendir(path);
}

static struct dirent *leftOutReaddir(DIR *dir) {
    struct dirent *entry;
    do entry = nextReaddir(dir);
    while (entry && leftOutHidden && isLeftOutFile(entry->d_name));
    return entry;
}

static void readOpenedFile(const char *path, FILE *file) {
    static unsigned char head[SAVE_HEAD_MAX];
    unsigned char first[4];
    if (pread(fileno(file), first, sizeof first, 0) != sizeof first) return;
    if (!isSaveFile(path, (int)readLittleEndian32(first))) return;
    ssize_t size = pread(fileno(file), head, sizeof head, 0);
    noteSaveOpened(file, head, size > 0 ? (size_t)size : 0);
}

static FILE *leftOutFopen(const char *path, const char *mode) {
    if (mode[0] != 'w' || !isConfigPath(path)) {
        FILE *file = nextFopen(path, mode);
        if (file && mode[0] == 'r') readOpenedFile(path, file);
        return file;
    }
    char fresh[MAX_PATH];
    if (buildPath(gameConfigPath, sizeof gameConfigPath, __func__, "%s", path) && buildPath(fresh, sizeof fresh, __func__, "%s.new", path) &&
        (gameConfigFile = nextFopen(fresh, mode))) return gameConfigFile;
    writeLogError("coe5config_kept_as_it_was", "reason=config_write_failed");
    return nextFopen("/dev/null", mode);
}

static int leftOutFclose(FILE *file) {
    struct stat about;
    if (file && file == openedSave) noteSaveClosed(file, ftello(file), fstat(fileno(file), &about) ? 0 : about.st_size);
    int ours = file && file == gameConfigFile, result = nextFclose(file);
    if (ours) gameConfigFile = NULL, finishGameConfigWrite(result == 0);
    return result;
}

static const struct { const char *name; void *hook; void **next; } LEFT_OUT_IMPORTS[] = {
    {"glClear", (void *)leftOutGlClear, (void **)&nextGlClear},
    {"fclose", (void *)leftOutFclose, (void **)&nextFclose}, {"fopen", (void *)leftOutFopen, (void **)&nextFopen},
    {"readdir", (void *)leftOutReaddir, (void **)&nextReaddir}, {"opendir", (void *)leftOutOpendir, (void **)&nextOpendir},
};
#else
static HANDLE (WINAPI *nextFindFirst)(LPCWSTR path, FINDEX_INFO_LEVELS level, LPVOID data, FINDEX_SEARCH_OPS op, LPVOID filter, DWORD flags);
static BOOL (WINAPI *nextFindNext)(HANDLE find, WIN32_FIND_DATAW *data);
static HANDLE (WINAPI *nextCreateFile)(LPCWSTR path, DWORD access, DWORD share, SECURITY_ATTRIBUTES *security, DWORD how, DWORD flags, HANDLE like);
static BOOL (WINAPI *nextCloseHandle)(HANDLE handle);
static HANDLE gameConfigFile = INVALID_HANDLE_VALUE;

static const char *plainPathEnd(LPCWSTR path, char *out, size_t size) {
    size_t length = wcslen(path), from = length >= size ? length - size + 1 : 0, n = 0;
    for (size_t i = from; i < length; i++) out[n++] = path[i] < 0x80 ? (char)path[i] : '?';
    out[n] = '\0';
    return out;
}

static BOOL WINAPI leftOutFindNext(HANDLE find, WIN32_FIND_DATAW *data) {
    char name[MAX_PATH];
    BOOL more;
    do more = nextFindNext(find, data);
    while (more && leftOutHidden && isLeftOutFile(plainPathEnd(data->cFileName, name, sizeof name)));
    return more;
}

static HANDLE WINAPI leftOutFindFirst(LPCWSTR path, FINDEX_INFO_LEVELS level, LPVOID data, FINDEX_SEARCH_OPS op, LPVOID filter, DWORD flags) {
    char name[MAX_PATH];
    noteGameListing(plainPathEnd(path, name, sizeof name));
    HANDLE find = nextFindFirst(path, level, data, op, filter, flags);
    if (find == INVALID_HANDLE_VALUE || !leftOutHidden || !isLeftOutFile(plainPathEnd(((WIN32_FIND_DATAW *)data)->cFileName, name, sizeof name))) return find;
    if (leftOutFindNext(find, data)) return find;
    FindClose(find);
    SetLastError(ERROR_FILE_NOT_FOUND);
    return INVALID_HANDLE_VALUE;
}

static void readOpenedFile(const char *path, HANDLE file) {
    static unsigned char head[SAVE_HEAD_MAX];
    unsigned char first[4];
    DWORD size = 0;
    LARGE_INTEGER start = {0};
    if (GetFileType(file) != FILE_TYPE_DISK) return;
    if (ReadFile(file, first, sizeof first, &size, NULL) && size == sizeof first && isSaveFile(path, (int)readLittleEndian32(first))) {
        SetFilePointerEx(file, start, NULL, FILE_BEGIN);
        if (!ReadFile(file, head, sizeof head, &size, NULL)) size = 0;
        noteSaveOpened(file, head, size);
    }
    SetFilePointerEx(file, start, NULL, FILE_BEGIN);
}

static int setGameConfigPath(LPCWSTR path) {
    BOOL lost = FALSE;
    if (WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, path, -1, gameConfigPath, sizeof gameConfigPath, NULL, &lost) && !lost) return 1;
    return buildPath(gameConfigPath, sizeof gameConfigPath, __func__, "%s" PATH_SEP CONFIG_FILE, gameUserFolder);
}

static HANDLE WINAPI leftOutCreateFile(LPCWSTR path, DWORD access, DWORD share, SECURITY_ATTRIBUTES *security, DWORD how, DWORD flags, HANDLE like) {
    char end[MAX_PATH];
    plainPathEnd(path, end, sizeof end);
    if (!(access & GENERIC_WRITE) || !isConfigPath(end)) {
        HANDLE file = nextCreateFile(path, access, share, security, how, flags, like);
        DWORD error = GetLastError();
        if (file != INVALID_HANDLE_VALUE && access & GENERIC_READ && !(access & GENERIC_WRITE) && !(flags & FILE_FLAG_OVERLAPPED)) readOpenedFile(end, file);
        SetLastError(error);
        return file;
    }
    WCHAR fresh[MAX_PATH * 2];
    size_t length = wcslen(path);
    if (setGameConfigPath(path) && length + 5 <= sizeof fresh / sizeof fresh[0]) {
        memcpy(fresh, path, length * sizeof fresh[0]);
        memcpy(fresh + length, L".new", 5 * sizeof fresh[0]);
        gameConfigFile = nextCreateFile(fresh, access, share, security, how, flags, like);
        if (gameConfigFile != INVALID_HANDLE_VALUE) return gameConfigFile;
    }
    writeLogError("coe5config_kept_as_it_was", "reason=config_write_failed error=%lu", GetLastError());
    return nextCreateFile(L"NUL", access, share, security, OPEN_EXISTING, flags, like);
}

static BOOL WINAPI leftOutCloseHandle(HANDLE handle) {
    LARGE_INTEGER start = {0}, at, size;
    if (handle && handle == openedSave && SetFilePointerEx(handle, start, &at, FILE_CURRENT) && GetFileSizeEx(handle, &size)) noteSaveClosed(handle, at.QuadPart, size.QuadPart);
    int ours = handle != INVALID_HANDLE_VALUE && handle == gameConfigFile;
    BOOL result = nextCloseHandle(handle);
    if (ours) gameConfigFile = INVALID_HANDLE_VALUE, finishGameConfigWrite(result != 0);
    return result;
}

static const struct { const char *name; void *hook; void **next; } LEFT_OUT_IMPORTS[] = {
    {"glClear", (void *)leftOutGlClear, (void **)&nextGlClear},
    {"CloseHandle", (void *)leftOutCloseHandle, (void **)&nextCloseHandle}, {"CreateFileW", (void *)leftOutCreateFile, (void **)&nextCreateFile},
    {"FindNextFileW", (void *)leftOutFindNext, (void **)&nextFindNext}, {"FindFirstFileExW", (void *)leftOutFindFirst, (void **)&nextFindFirst},
};
#endif
#define LEFT_OUT_IMPORT_COUNT (int)(sizeof LEFT_OUT_IMPORTS / sizeof LEFT_OUT_IMPORTS[0])

static int canLeaveModsOut(void) {
    for (int i = 0; i < LEFT_OUT_IMPORT_COUNT; i++)
        if (!pointGameImport(gameBase, LEFT_OUT_IMPORTS[i].name, NULL, NULL)) {
            writeLogError("left_out_mods_unavailable", "reason=no_import name=%s", LEFT_OUT_IMPORTS[i].name);
            return 0;
        }
    return 1;
}

static void installLeftOutMods(void) {
    int installed = 0;
    while (installed < LEFT_OUT_IMPORT_COUNT && pointGameImport(gameBase, LEFT_OUT_IMPORTS[installed].name, LEFT_OUT_IMPORTS[installed].hook, LEFT_OUT_IMPORTS[installed].next)) installed++;
    writeInstallLog("left_out_mods_installed", installed, LEFT_OUT_IMPORT_COUNT);
}
