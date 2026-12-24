#pragma once
#include <errno.h>
#ifndef _WIN32
#include <unistd.h>
#endif

#ifdef _WIN32
#define OFFICIAL_SEP "\\"
#else
#define OFFICIAL_SEP "/"
#endif
#define OFFICIAL_SESSION_FILE      "official_session.txt"
#define OFFICIAL_CONFIG_BACKUP_FILE "coe5config_before_official"
#define OFFICIAL_SESSION_MODS       500
#define OFFICIAL_MOD_NAME           256
#define OFFICIAL_SESSION_BYTES      (2 * OFFICIAL_SESSION_MODS * (OFFICIAL_MOD_NAME + 16))

typedef struct {
    int count;
    char names[OFFICIAL_SESSION_MODS][OFFICIAL_MOD_NAME];
} OfficialModList;

static __attribute__((unused)) int officialListHas(const OfficialModList *list, const char *name) {
    for (int i = 0; i < list->count; i++)
        if (!strcmp(list->names[i], name)) return 1;
    return 0;
}

static __attribute__((unused)) int officialListAdd(OfficialModList *list, const char *name) {
    if (officialListHas(list, name)) return 1;
    if (list->count >= OFFICIAL_SESSION_MODS || strlen(name) >= OFFICIAL_MOD_NAME) return 0;
    snprintf(list->names[list->count++], OFFICIAL_MOD_NAME, "%s", name);
    return 1;
}

static __attribute__((unused)) int officialConfigListBounds(const unsigned char *data, size_t len, size_t *start, size_t *end) {
    if (len < CONFIG_MODS_OFFSET) return 0;
    unsigned version = readLittleEndian32(data);
    if (version < CONFIG_VERSION_MIN || version > CONFIG_VERSION_MAX) return 0;
    size_t pos = CONFIG_MODS_OFFSET;
    for (;;) {
        size_t nameStart = pos;
        while (pos < len && data[pos] != CONFIG_KEY) pos++;
        if (pos >= len) return 0;
        pos++;
        if (pos - 1 == nameStart) break;
    }
    *start = CONFIG_MODS_OFFSET;
    *end = pos;
    return 1;
}

static __attribute__((unused)) int officialConfigList(const unsigned char *data, size_t len, OfficialModList *out) {
    size_t start, end;
    out->count = 0;
    if (!officialConfigListBounds(data, len, &start, &end)) return 0;
    for (size_t pos = start; pos + 1 < end;) {
        char name[OFFICIAL_MOD_NAME];
        size_t n = 0;
        while (data[pos] != CONFIG_KEY) {
            if (n + 1 < sizeof name) name[n++] = (char)(data[pos] ^ CONFIG_KEY);
            pos++;
        }
        name[n] = '\0';
        pos++;
        if (out->count < OFFICIAL_SESSION_MODS) snprintf(out->names[out->count++], OFFICIAL_MOD_NAME, "%s", name);
    }
    return 1;
}

static __attribute__((unused)) const char *officialSetConfigList(unsigned char *data, size_t *len, size_t cap, const OfficialModList *list,
                                                                 const OfficialModList *drop) {
    size_t start, end, size = 1;
    if (!officialConfigListBounds(data, *len, &start, &end)) return "config_unreadable";
    for (int i = 0; i < list->count; i++)
        if (!drop || !officialListHas(drop, list->names[i])) size += strlen(list->names[i]) + 1;
    if (*len - (end - start) + size > cap) return "config_too_big";
    memmove(data + start + size, data + end, *len - end);
    *len = *len - (end - start) + size;
    size_t pos = start;
    for (int i = 0; i < list->count; i++) {
        if (drop && officialListHas(drop, list->names[i])) continue;
        for (const char *c = list->names[i]; *c; c++) data[pos++] = (unsigned char)*c ^ CONFIG_KEY;
        data[pos++] = CONFIG_KEY;
    }
    data[pos] = CONFIG_KEY;
    return NULL;
}

#define OFFICIAL_FILE_TRIES 10

static __attribute__((unused)) void waitForOfficialFile(void) {
#ifdef _WIN32
    Sleep(50);
#else
    usleep(50000);
#endif
}

static __attribute__((unused)) const char *officialReadFile(const char *path, unsigned char *data, size_t cap, size_t *len) {
    for (int tries = 0; tries < OFFICIAL_FILE_TRIES; tries++) {
        if (tries) waitForOfficialFile();
        FILE *f = fopen(path, "rb");
        if (!f && errno == ENOENT) return "config_missing";
        if (!f) continue;
        *len = fread(data, 1, cap, f);
        int failed = ferror(f);
        fclose(f);
        if (!failed) return *len == cap ? "config_too_big" : NULL;
    }
    return "config_unreadable";
}

static __attribute__((unused)) int officialMoveFresh(const char *fresh, const char *path, int written) {
#ifdef _WIN32
    for (int tries = 0; written && tries < OFFICIAL_FILE_TRIES; tries++) {
        if (tries) waitForOfficialFile();
        if (MoveFileExA(fresh, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return 1;
        if (GetLastError() != ERROR_SHARING_VIOLATION && GetLastError() != ERROR_ACCESS_DENIED) break;
    }
#else
    if (written && rename(fresh, path) == 0) return 1;
#endif
    remove(fresh);
    return 0;
}

static __attribute__((unused)) const char *officialReplaceFile(const char *path, const unsigned char *data, size_t len) {
    char fresh[MAX_PATH];
    if (!buildPath(fresh, sizeof fresh, __func__, "%s.new", path)) return "config_write_failed";
    return officialMoveFresh(fresh, path, writeWholeFile(fresh, data, len)) ? NULL : "config_write_failed";
}

static __attribute__((unused)) int officialWriteSession(const char *path, const char *state, const OfficialModList *enabled,
                                                        const OfficialModList *drop) {
    char fresh[MAX_PATH];
    if (!buildPath(fresh, sizeof fresh, __func__, "%s.new", path)) return 0;
    FILE *f = fopen(fresh, "w");
    if (!f) return 0;
    int ok = fprintf(f, "# CoE5SE: the mods enabled before an official game, put back when it ends.\nversion 1\nstate %s\n", state) > 0;
    for (int i = 0; ok && i < enabled->count; i++) ok = fprintf(f, "enabled %s\n", enabled->names[i]) > 0;
    for (int i = 0; ok && i < drop->count; i++) ok = fprintf(f, "off %s\n", drop->names[i]) > 0;
    return officialMoveFresh(fresh, path, fclose(f) == 0 && ok);
}

static __attribute__((unused)) int officialRemoveFile(const char *path) {
    for (int tries = 0; tries < OFFICIAL_FILE_TRIES; tries++) {
        if (tries) waitForOfficialFile();
        if (!remove(path) || errno == ENOENT) return 1;
    }
    return 0;
}

static __attribute__((unused)) const char *officialLoadSession(const char *path, char *state, size_t stateSize, OfficialModList *enabled,
                                                               OfficialModList *drop) {
    static unsigned char data[OFFICIAL_SESSION_BYTES];
    size_t len = 0;
    int version = 0;
    state[0] = '\0';
    enabled->count = drop->count = 0;
    const char *reason = officialReadFile(path, data, sizeof data, &len);
    if (reason) return !strcmp(reason, "config_missing") ? "session_missing" : !strcmp(reason, "config_unreadable") ? "session_held" : "session_unreadable";
    for (size_t at = 0; at < len;) {
        char line[OFFICIAL_MOD_NAME + 16];
        size_t size = 0;
        for (; at < len && data[at] != '\n'; at++)
            if (size + 1 < sizeof line && data[at] != '\r') line[size++] = (char)data[at];
        at++;
        line[size] = '\0';
        if (!strncmp(line, "version ", 8)) version = atoi(line + 8);
        else if (!strncmp(line, "state ", 6)) snprintf(state, stateSize, "%.*s", (int)(stateSize - 1), line + 6);
        else if (!strncmp(line, "enabled ", 8)) officialListAdd(enabled, line + 8);
        else if (!strncmp(line, "off ", 4)) officialListAdd(drop, line + 4);
    }
    return version == 1 && state[0] && officialListHas(drop, COE5SE_MOD) ? NULL : "session_unreadable";
}

static __attribute__((unused)) int officialSessionWaits(const char *path) {
    static OfficialModList enabled, drop;
    char state[32];
    const char *reason = officialLoadSession(path, state, sizeof state, &enabled, &drop);
    return reason ? strcmp(reason, "session_missing") != 0 : strcmp(state, "pending") != 0;
}

static __attribute__((unused)) const char *officialSessionStrip(const char *config, const char *backup, const char *session,
                                                                const OfficialModList *enabled, const OfficialModList *drop) {
    static unsigned char data[CONFIG_MAX];
    static OfficialModList now;
    size_t len;
    if (backup && officialSessionWaits(session)) return "session_waiting";
    const char *reason = officialReadFile(config, data, sizeof data, &len);
    if (reason) return reason;
    if (backup && (!officialConfigList(data, len, &now) || !officialListHas(&now, COE5SE_MOD))) return "coe5se_off";
    if (backup && !writeWholeFile(backup, data, len)) return "backup_write_failed";
    if (!officialWriteSession(session, "active", enabled, drop)) return "session_write_failed";
    reason = officialSetConfigList(data, &len, sizeof data, enabled, drop);
    if (!reason) reason = officialReplaceFile(config, data, len);
    if (reason && backup && !officialRemoveFile(session)) writeLogError("official_session_kept", "ok=0 reason=remove_failed after=%s", reason);
    return reason;
}

static __attribute__((unused)) int officialReadConfigList(const char *path, OfficialModList *out) {
    static unsigned char data[CONFIG_MAX];
    size_t len;
    out->count = 0;
    return !officialReadFile(path, data, sizeof data, &len) && officialConfigList(data, len, out);
}

static __attribute__((unused)) int officialListsMatch(const OfficialModList *a, const OfficialModList *b) {
    if (a->count != b->count) return 0;
    for (int i = 0; i < a->count; i++)
        if (strcmp(a->names[i], b->names[i])) return 0;
    return 1;
}

static __attribute__((unused)) const char *officialSessionRestore(const char *config, const char *backup, const char *session, const char *done,
                                                                  const char *doneText, const OfficialModList *enabled) {
    static unsigned char data[CONFIG_MAX];
    static OfficialModList saved;
    size_t len;
    const char *reason = officialReadFile(config, data, sizeof data, &len);
    if (reason && strcmp(reason, "config_missing")) return reason;
    if (!reason) reason = officialSetConfigList(data, &len, sizeof data, enabled, NULL);
    if (reason) {
        if (!officialReadConfigList(backup, &saved) || !officialListsMatch(&saved, enabled) || officialReadFile(backup, data, sizeof data, &len)) return reason;
        writeLogWarning("official_config_from_backup", "reason=%s", reason);
    }
    if ((reason = officialReplaceFile(config, data, len))) return reason;
    FILE *f = fopen(done, "w");
    if (f) {
        fprintf(f, "%s\n", doneText);
        fclose(f);
    }
    if (!officialRemoveFile(session)) writeLogError("official_session_kept", "ok=0 reason=remove_failed after=restored");
    return NULL;
}

typedef enum {
    OFFICIAL_RECOVER_NONE,
    OFFICIAL_RECOVER_CLEARED,
    OFFICIAL_RECOVER_RESTORED,
    OFFICIAL_RECOVER_FAILED
} OfficialRecovery;

static __attribute__((unused)) int officialListHolds(const OfficialModList *list, const OfficialModList *names) {
    for (int i = 0; i < names->count; i++)
        if (strcmp(names->names[i], COE5SE_MOD) && !officialListHas(list, names->names[i])) return 0;
    return 1;
}

static __attribute__((unused)) OfficialRecovery officialSessionRecover(const char *config, const char *backup, const char *session, const char *done,
                                                                       const char *doneText, int *mods, const char **reason) {
    static unsigned char data[CONFIG_MAX];
    static OfficialModList enabled, drop, now;
    char state[32];
    size_t len;
    *mods = 0;
    *reason = "-";
    const char *failed = officialLoadSession(session, state, sizeof state, &enabled, &drop);
    if (failed && !strcmp(failed, "session_missing")) return OFFICIAL_RECOVER_NONE;
    if (failed && !strcmp(failed, "session_held")) {
        *reason = failed;
        return OFFICIAL_RECOVER_FAILED;
    }
    int whole = !failed && !strcmp(state, "active"), clear = !failed && !strcmp(state, "pending");
    if (clear) *reason = "pending";
    if (!whole && !clear) {
        *reason = "session_unreadable";
        failed = officialReadFile(backup, data, sizeof data, &len);
        if (failed && !strcmp(failed, "config_unreadable")) {
            *reason = "backup_held";
            return OFFICIAL_RECOVER_FAILED;
        }
        clear = failed || !officialConfigList(data, len, &enabled) || !officialListHas(&enabled, COE5SE_MOD);
    }
    if (!clear) {
        failed = officialReadFile(config, data, sizeof data, &len);
        if (failed && !strcmp(failed, "config_unreadable")) {
            *reason = failed;
            return OFFICIAL_RECOVER_FAILED;
        }
        int listed = !failed && officialConfigList(data, len, &now);
        int changed = listed && !officialListHolds(&enabled, &now);
        if (changed && whole && !officialListHolds(&now, &drop)) {
            for (int i = 0; i < now.count; i++)
                if (strcmp(now.names[i], COE5SE_MOD)) officialListAdd(&enabled, now.names[i]);
        } else if (listed ? changed : !whole) {
            clear = 1;
            if (whole) *reason = "later_list";
        }
    }
    if (clear) {
        if (!officialRemoveFile(session)) writeLogError("official_session_kept", "ok=0 reason=remove_failed after=%s", *reason);
        return OFFICIAL_RECOVER_CLEARED;
    }
    failed = officialSessionRestore(config, backup, session, done, doneText, &enabled);
    if (failed) {
        *reason = failed;
        return OFFICIAL_RECOVER_FAILED;
    }
    *mods = enabled.count;
    return OFFICIAL_RECOVER_RESTORED;
}
