#pragma once
#include <stddef.h>
#include <string.h>
#ifndef _WIN32
#include <sys/attr.h>
#endif
#include "approvals.h"
#include "settings_files.h"

#define STORAGE_NAME_MAX   64
#define STORAGE_NAME_BYTES (3 * STORAGE_NAME_MAX)
#define STORAGE_TEXT_MAX   1024
#define STORAGE_FILE_MAX   (1024 * 1024)
#define STORAGE_AREA_DEFAULT_MB 10
#define STORAGE_AREA_CEILING_MB 100
#define STORAGE_AREA_NAME_MAX 255
#define STORAGE_DATA_DIR   "coe5se_data"

static const char *storageNameProblemUpTo(const char *name, size_t max) {
    if (!name || !name[0]) return "empty_name";
    size_t len = strlen(name);
    if (len > max) return "name_too_long";
    for (const char *c = name; *c; c++)
        if ((unsigned char)*c < 0x20 || strchr("/\\:*?\"<>|", *c)) return "bad_character";
    if (name[0] == ' ' || name[0] == '.' || name[len - 1] == ' ' || name[len - 1] == '.') return "bad_name";
    static const char *const DEVICES[] = {"con", "prn", "aux", "nul"};
    size_t stem = strcspn(name, ".");
    while (stem && name[stem - 1] == ' ') stem--;
    for (size_t i = 0; i < sizeof DEVICES / sizeof DEVICES[0]; i++)
        if (stem == 3 && !_strnicmp(name, DEVICES[i], 3)) return "reserved_name";
    if (stem >= 4 && (!_strnicmp(name, "com", 3) || !_strnicmp(name, "lpt", 3))) {
        const char *digit = name + 3;
        if (stem == 4 && ((*digit >= '1' && *digit <= '9') || strchr("\xB9\xB2\xB3", *digit))) return "reserved_name";
        if (stem == 5 && (!strncmp(digit, "\xC2\xB9", 2) || !strncmp(digit, "\xC2\xB2", 2) || !strncmp(digit, "\xC2\xB3", 2))) return "reserved_name";
    }
    return NULL;
}
static const char *storageNameProblem(const char *name) { return storageNameProblemUpTo(name, STORAGE_NAME_MAX); }
static const char *storageFileNameProblem(const char *name) {
    const char *problem = storageNameProblemUpTo(name, STORAGE_NAME_BYTES);
    if (problem) return problem;
    int characters = 0;
    for (const char *c = name; *c; c++) characters += ((unsigned char)*c & 0xC0) != 0x80;
    return characters > STORAGE_NAME_MAX ? "name_too_long" : NULL;
}
static const char *storageAreaProblem(const char *mod) { return storageNameProblemUpTo(mod, STORAGE_AREA_NAME_MAX); }

// @platform-split storage_stored_name: Windows asks FindFirstFileA, a Mac getattrlist
static int storageStoredName(const char *path, char *out, size_t size) {
#ifdef _WIN32
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(path, &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    FindClose(h);
    size_t len = strlen(fd.cFileName);
    if (len >= size) return 0;
    memcpy(out, fd.cFileName, len + 1);
    return 1;
#else
    struct attrlist want = {.bitmapcount = ATTR_BIT_MAP_COUNT, .commonattr = ATTR_CMN_NAME};
    typedef struct {
        uint32_t length;
        attrreference_t name;
        char text[MAX_PATH];
    } __attribute__((aligned(4), packed)) NameReply;
    NameReply got;
    if (getattrlist(path, &want, &got, sizeof got, FSOPT_NOFOLLOW)) return 0;
    size_t start = offsetof(NameReply, name) + (size_t)got.name.attr_dataoffset;
    if (got.name.attr_dataoffset < 0 || start >= sizeof got || got.name.attr_length > sizeof got - start) return 0;
    const char *name = (const char *)&got + start;
    size_t len = strnlen(name, got.name.attr_length);
    if (len >= size) return 0;
    memcpy(out, name, len);
    out[len] = '\0';
    return 1;
#endif
}

// ---- Data files: every path is UTF-8 ---------------------------------------------------------------

static int storageIsUtf8(const char *text) {
    for (const unsigned char *c = (const unsigned char *)text; *c;) {
        int more = *c < 0x80 ? 0 : *c >= 0xC2 && *c <= 0xDF ? 1 : (*c & 0xF0) == 0xE0 ? 2 : *c >= 0xF0 && *c <= 0xF4 ? 3 : -1;
        if (more < 0 || (*c == 0xE0 && c[1] < 0xA0) || (*c == 0xED && c[1] > 0x9F) || (*c == 0xF0 && c[1] < 0x90) || (*c == 0xF4 && c[1] > 0x8F))
            return 0;
        for (c++; more; more--, c++)
            if ((*c & 0xC0) != 0x80) return 0;
    }
    return 1;
}
static int storageIsAscii(const char *text) {
    for (; *text; text++)
        if ((unsigned char)*text >= 0x80) return 0;
    return 1;
}

// @platform-split storage_utf8_paths: Windows' W calls on a UTF-8 path made UTF-16, and the system code page's text to and from UTF-8; a Mac's file calls take UTF-8 as it is, and it has no code page
#ifdef _WIN32
#define STORAGE_PATH_MAX (3 * MAX_PATH)
static int storageWidePath(const char *path, wchar_t out[MAX_PATH]) {
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, out, MAX_PATH) > 0;
}
static int storageSystemToUtf8(const char *text, char *out, size_t size) {
    wchar_t wide[MAX_PATH];
    return MultiByteToWideChar(CP_ACP, 0, text, -1, wide, MAX_PATH) > 0 && WideCharToMultiByte(CP_UTF8, 0, wide, -1, out, (int)size, NULL, NULL) > 0;
}
static int storageUtf8ToSystem(const char *text, char *out, size_t size) {
    wchar_t wide[MAX_PATH];
    CPINFO page;
    BOOL lost = FALSE;
    return GetCPInfo(CP_ACP, &page) && page.MaxCharSize == 1 && storageWidePath(text, wide) &&
           WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, wide, -1, out, (int)size, NULL, &lost) > 0 && !lost;
}
#else
#define STORAGE_PATH_MAX MAX_PATH
static int storageSystemToUtf8(const char *text, char *out, size_t size) { return (size_t)snprintf(out, size, "%s", text) < size; }
static int storageUtf8ToSystem(const char *text, char *out, size_t size) { return (size_t)snprintf(out, size, "%s", text) < size; }
#endif
static int (*storageFromSystem)(const char *text, char *out, size_t size) = storageSystemToUtf8;
static int (*storageToSystem)(const char *text, char *out, size_t size) = storageUtf8ToSystem;

static int storagePathFits(const char *path, int spare) {
#ifdef _WIN32
    wchar_t wide[MAX_PATH];
    return storageWidePath(path, wide) && wcslen(wide) + (size_t)spare < MAX_PATH;
#else
    return strlen(path) + (size_t)spare < MAX_PATH;
#endif
}
static int storageExists(const char *path) {
#ifdef _WIN32
    wchar_t wide[MAX_PATH];
    return storageWidePath(path, wide) && GetFileAttributesW(wide) != INVALID_FILE_ATTRIBUTES;
#else
    return GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES;
#endif
}
static FILE *storageOpen(const char *path, int write) {
#ifdef _WIN32
    wchar_t wide[MAX_PATH];
    return storageWidePath(path, wide) ? _wfopen(wide, write ? L"wb" : L"rb") : NULL;
#else
    return fopen(path, write ? "wb" : "rb");
#endif
}
static void storageMakeFolder(const char *path) {
#ifdef _WIN32
    wchar_t wide[MAX_PATH];
    if (storageWidePath(path, wide)) CreateDirectoryW(wide, NULL);
#else
    CreateDirectoryA(path, NULL);
#endif
}
static int storageDeleteFile(const char *path) {
#ifdef _WIN32
    wchar_t wide[MAX_PATH];
    return storageWidePath(path, wide) && DeleteFileW(wide);
#else
    return remove(path) == 0;
#endif
}

typedef struct {
    HANDLE handle;
#ifdef _WIN32
    WIN32_FIND_DATAW data;
#else
    WIN32_FIND_DATAA data;
#endif
    char name[STORAGE_PATH_MAX];
    int isFolder;
} StorageFind;
static int storageFindTake(StorageFind *f) {
#ifdef _WIN32
    if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, f->data.cFileName, -1, f->name, sizeof f->name, NULL, NULL) <= 0) return 0;
#else
    snprintf(f->name, sizeof f->name, "%s", f->data.cFileName);
#endif
    f->isFolder = (f->data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
    return strcmp(f->name, ".") && strcmp(f->name, "..");
}
static int storageFindNext(StorageFind *f) {
#ifdef _WIN32
    while (FindNextFileW(f->handle, &f->data))
#else
    while (FindNextFileA(f->handle, &f->data))
#endif
        if (storageFindTake(f)) return 1;
    return 0;
}
static void storageFindEnd(StorageFind *f) {
    if (f->handle != INVALID_HANDLE_VALUE) FindClose(f->handle);
    f->handle = INVALID_HANDLE_VALUE;
}
static int storageFindFirst(StorageFind *f, const char *pattern) {
    f->handle = INVALID_HANDLE_VALUE;
#ifdef _WIN32
    wchar_t wide[MAX_PATH];
    if (storageWidePath(pattern, wide)) f->handle = FindFirstFileW(wide, &f->data);
#else
    f->handle = FindFirstFileA(pattern, &f->data);
#endif
    return f->handle != INVALID_HANDLE_VALUE && (storageFindTake(f) || storageFindNext(f));
}

static int storageIsStoredAs(const char *path, const char *name) {
    StorageFind find;
    int same = storageFindFirst(&find, path) && !strncmp(find.name, name, strlen(name));
    storageFindEnd(&find);
    return same;
}

static int storageFindPath(const char *folder, const char *name, const char *extension, char *out, size_t size) {
    char older[STORAGE_PATH_MAX], path[STORAGE_PATH_MAX];
    int differs = !storageIsAscii(name) && storageFromSystem(name, older, sizeof older) && strcmp(older, name);
    int utf8 = storageIsUtf8(name) || !differs;
    if (!buildPath(out, size, __func__, "%s" USER_DIR_SEP "%s%s", folder, utf8 ? name : older, extension)) return 0;
    if (utf8 && differs && !storageExists(out) && buildPath(path, sizeof path, __func__, "%s" USER_DIR_SEP "%s%s", folder, older, extension) &&
        storageIsStoredAs(path, older))
        snprintf(out, size, "%s", path);
    return 1;
}

static void storageScriptName(const char *disk, char *out, size_t size) {
    char bytes[STORAGE_PATH_MAX], back[STORAGE_PATH_MAX];
    int older = !storageIsAscii(disk) && storageToSystem(disk, bytes, sizeof bytes) && storageIsUtf8(bytes) &&
                storageFromSystem(bytes, back, sizeof back) && !strcmp(back, disk) && !storageFileNameProblem(bytes);
    snprintf(out, size, "%s", older ? bytes : disk);
}

// @platform-split storage_file_bytes: Windows asks GetFileAttributesExW, a Mac stat
static long long storageFileBytes(const char *path) {
#ifdef _WIN32
    WIN32_FILE_ATTRIBUTE_DATA data;
    wchar_t wide[MAX_PATH];
    if (!storageWidePath(path, wide) || !GetFileAttributesExW(wide, GetFileExInfoStandard, &data)) return 0;
    return (long long)(((unsigned long long)data.nFileSizeHigh << 32) | data.nFileSizeLow);
#else
    struct stat st;
    return stat(path, &st) || !S_ISREG(st.st_mode) ? 0 : (long long)st.st_size;
#endif
}

static const char *const STORAGE_GAME_FOLDERS[] = {"mods", "maps", "saves", "gamelogs", "coe5config", "oldworkshop", "oldipadr",
                                                   COE5SE_USER_DIR, MOD_SETTINGS_DIR, SETTINGS_INI_DIR, STORAGE_DATA_DIR};
static int storageIsGameFolder(const char *name) {
    for (size_t i = 0; i < sizeof STORAGE_GAME_FOLDERS / sizeof STORAGE_GAME_FOLDERS[0]; i++)
        if (!_stricmp(name, STORAGE_GAME_FOLDERS[i])) return 1;
    return 0;
}

// @platform-split storage_move: Windows MoveFileExW and RemoveDirectoryW, a Mac renamex_np with RENAME_EXCL, rename and rmdir
static int storageMoveFile(const char *from, const char *to, int replace) {
#ifdef _WIN32
    wchar_t wideFrom[MAX_PATH], wideTo[MAX_PATH];
    return storageWidePath(from, wideFrom) && storageWidePath(to, wideTo) &&
           MoveFileExW(wideFrom, wideTo, MOVEFILE_WRITE_THROUGH | (replace ? MOVEFILE_REPLACE_EXISTING : 0)) != 0;
#else
    return (replace ? rename(from, to) : renamex_np(from, to, RENAME_EXCL)) == 0;
#endif
}
static int storageRemoveEmptyFolder(const char *path) {
#ifdef _WIN32
    wchar_t wide[MAX_PATH];
    return storageWidePath(path, wide) && RemoveDirectoryW(wide) != 0;
#else
    return rmdir(path) == 0;
#endif
}

static const char *iniNameProblem(const char *text, int key) {
    size_t len = strlen(text);
    if (len > STORAGE_TEXT_MAX) return "too_long";
    if (key && !len) return "empty_key";
    if (strpbrk(text, "\r\n]")) return "bad_character";
    if (key && (strchr(text, '=') || strchr("[;#", text[0]))) return "bad_character";
    if (len && (text[0] == ' ' || text[0] == '\t' || text[len - 1] == ' ' || text[len - 1] == '\t')) return "outer_space";
    return NULL;
}

static const char *iniValueProblem(const char *text, size_t len) {
    if (len > STORAGE_TEXT_MAX) return "too_long";
    if (memchr(text, '\n', len) || memchr(text, '\r', len) || memchr(text, '\0', len)) return "bad_character";
    if (len && (text[0] == ' ' || text[0] == '\t' || text[len - 1] == ' ' || text[len - 1] == '\t')) return "outer_space";
    return NULL;
}

static char *iniTrim(char *start, char *end) {
    while (start < end && (*start == ' ' || *start == '\t')) start++;
    while (end > start && (end[-1] == ' ' || end[-1] == '\t')) end--;
    *end = '\0';
    return start;
}

static int iniParse(char *text, void (*pair)(void *ctx, const char *section, const char *key, const char *value), void *ctx,
                    int *firstBad) {
    const char *section = "";
    int bad = 0, number = 0;
    char *line = text;
    if (firstBad) *firstBad = 0;
    while (line && *line) {
        number++;
        char *end = strchr(line, '\n');
        char *next = end ? end + 1 : NULL;
        if (!end) end = line + strlen(line);
        if (end > line && end[-1] == '\r') end--;
        char *t = iniTrim(line, end);
        if (!*t || *t == ';' || *t == '#') {
        } else if (*t == '[') {
            char *close = strchr(t, ']');
            if (close) section = iniTrim(t + 1, close);
            else if (!bad++ && firstBad) *firstBad = number;
        } else {
            char *eq = strchr(t, '=');
            if (eq) {
                char *value = iniTrim(eq + 1, eq + 1 + strlen(eq + 1));
                pair(ctx, section, iniTrim(t, eq), value);
            } else if (!bad++ && firstBad) {
                *firstBad = number;
            }
        }
        line = next;
    }
    return bad;
}
