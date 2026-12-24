#pragma once

#define TAUGHT_PATHS_VERSION         1
#define TAUGHT_PATH_ENTRY_BYTES      5
#define TAUGHT_PATHS_UNIT_BYTES_MAX  (8 + TAUGHT_PATHS_PER_UNIT * TAUGHT_PATH_ENTRY_BYTES)

static int installTaughtPaths(void);

static int anyTaughtPaths(void) { return taughtPathHolderCount > 0; }

// ---- The payload: PTHS and C5RP -----------------------------------------------------------------
static void startTaughtPathsPayload(SaveBuffer *out) {
    saveBufferInt(out, TAUGHT_PATHS_VERSION);
    saveBufferInt(out, taughtPathKeyCount);
    for (int k = 0; k < taughtPathKeyCount; k++) {
        unsigned char vanilla = (unsigned char)taughtPathKeys[k].vanilla;
        saveBufferAdd(out, &vanilla, 1);
        saveBufferString(out, taughtPathKeys[k].name);
    }
}

static void addTaughtPathsUnit(SaveBuffer *out, int unit) {
    const TaughtPathList *l = &unitTaughtPaths[unit];
    saveBufferInt(out, unit);
    saveBufferInt(out, l->count);
    for (int i = 0; i < l->count; i++) {
        const TaughtPath *t = &l->list[i];
        unsigned char entry[TAUGHT_PATH_ENTRY_BYTES] = {(unsigned char)(t->key & 0xff), (unsigned char)(t->key >> 8), t->level, (unsigned char)(t->removed | t->kept << 1), t->learned};
        saveBufferAdd(out, entry, sizeof entry);
    }
}

typedef void (*TaughtPathsUnitFn)(int unit, const TaughtPath *entries, int count);

static int readTaughtPathsPayload(const unsigned char *bytes, int size, TaughtPathsUnitFn use, int *dropped) {
    SaveCursor c = {bytes, bytes + size, 0};
    int version = saveCursorInt(&c), paths = saveCursorInt(&c);
    if (c.failed || version != TAUGHT_PATHS_VERSION || paths < 0 || paths > TAUGHT_PATH_KEYS_MAX) return 0;
    static short keys[TAUGHT_PATH_KEYS_MAX];
    for (int i = 0; i < paths; i++) {
        int vanilla = c.at < c.end ? *c.at++ : 2;
        char name[SAVE_STRING_MAX + 1];
        saveCursorString(&c, name, sizeof name);
        if (c.failed || vanilla > 1 || !name[0] || strlen(name) > SPELL_PATH_NAME_MAX) return 0;
        keys[i] = -1;
        if (use && (keys[i] = (short)addTaughtPathKey(name, vanilla)) < 0) (*dropped)++;
    }
    for (;;) {
        int unit = saveCursorInt(&c);
        if (c.failed) return 0;
        if (unit == -1) return c.at == c.end;
        int count = saveCursorInt(&c), kept = 0;
        if (c.failed || unit < 0 || unit >= UNIT_TABLE_MAX || count < 0 || count > TAUGHT_PATHS_PER_UNIT ||
            c.end - c.at < count * TAUGHT_PATH_ENTRY_BYTES) return 0;
        TaughtPath entries[TAUGHT_PATHS_PER_UNIT];
        for (int i = 0; i < count; i++, c.at += TAUGHT_PATH_ENTRY_BYTES) {
            int path = c.at[0] | c.at[1] << 8;
            if (path >= paths || c.at[2] > TAUGHT_LEVEL_MAX || c.at[3] > 3 || c.at[4] > TAUGHT_LEVEL_MAX) return 0;
            if (keys[path] >= 0) entries[kept++] = (TaughtPath){keys[path], c.at[2], c.at[3] & 1, c.at[4], c.at[3] >> 1};
        }
        if (use) use(unit, entries, kept);
    }
}

static void replaceUnitTaughtPaths(int unit, const TaughtPath *entries, int count) {
    clearUnitTaughtPaths(unit);
    for (int i = 0; i < count; i++) setTaughtPath(unit, entries[i]);
}

// ---- Saves and turn files: PTHS -----------------------------------------------------------------
static int turnFileReadPlayer(void);

static int taughtPathUnitWritten(int unit, int turnPlayer) {
    if (turnPlayer < 0) return unitTaughtPathCount(unit) && afflictionUnitInUse(unit);
    if (changedTaughtPathBits[unit / 8] & 1 << unit % 8) return 1;
    return unitTaughtPathCount(unit) && turnFileHoldsUnit(turnPlayer, unit);
}

static void addTaughtPathsChunks(SaveList *list) {
    settleUpgradedUnit();
    int turn = saveTailPlayer >= 0;
    if (!unitTaughtPaths || (turn && netRoleNow() != NET_ROLE_CLIENT)) return;
    if (!taughtPathHolderCount && (!turn || !changedTaughtPathUnits)) return;
    SaveBuffer chunk = {0};
    int chunks = 0, units = 0, dropped = 0, last = G32(RVA_UNIT_COUNT);
    for (int u = 0; u <= last && u < UNIT_TABLE_MAX; u++) {
        if (!taughtPathUnitWritten(u, saveTailPlayer)) continue;
        if (chunk.size && chunk.size + TAUGHT_PATHS_UNIT_BYTES_MAX + 4 > SAVE_CHUNK_MAX) {
            saveBufferInt(&chunk, -1);
            saveListAdd(list, SAVE_TAG_PTHS, &chunk);
            chunks++;
        }
        if (!chunk.size && chunks >= SAVE_PTHS_CHUNKS_MAX) {
            dropped++;
            continue;
        }
        if (!chunk.size) startTaughtPathsPayload(&chunk);
        addTaughtPathsUnit(&chunk, u);
        units++;
    }
    if (chunk.size) {
        saveBufferInt(&chunk, -1);
        saveListAdd(list, SAVE_TAG_PTHS, &chunk);
        chunks++;
    }
    if (dropped) writeLogError("taught_paths_dropped", "reason=too_many_chunks units=%d max=%d", dropped, SAVE_PTHS_CHUNKS_MAX);
    if (units) writeLog("taught_paths_written", "file=%s chunks=%d units=%d paths=%d", turn ? "turn" : "save", chunks, units, taughtPathKeyCount);
    if (turn) forgetChangedTaughtPathUnits();
}

static void useTaughtPathsChunks(const SaveChunk *const *chunks, int count, SaveFile kind) {
    int turn = kind == SAVE_FILE_TURN, player = turn ? turnFileReadPlayer() : -1;
    endTaughtPathRound();
    if (turn && !count) return;
    if (turn && (netRoleNow() != NET_ROLE_HOST || player < 0)) {
        writeLogWarning("taught_paths_refused", "reason=not_the_host_read");
        return;
    }
    if (!turn) clearAllTaughtPaths();
    if (!count) return;
    if (!installTaughtPaths()) {
        writeLogWarning("taught_paths_read", "file=%s reason=hooks_failed chunks=%d", SAVE_FILE_NAMES[kind], count);
        return;
    }
    int dropped = 0, bad = 0;
    for (int i = 0; i < count; i++) {
        if (readTaughtPathsPayload(chunks[i]->payload, chunks[i]->size, NULL, &dropped))
            readTaughtPathsPayload(chunks[i]->payload, chunks[i]->size, replaceUnitTaughtPaths, &dropped);
        else {
            bad++;
            writeLogWarning("taught_paths_read", "file=%s reason=bad_chunk chunk=%d bytes=%d", SAVE_FILE_NAMES[kind], i, chunks[i]->size);
        }
    }
    if (!turn) forgetChangedTaughtPathUnits();
    unitsChangeEpoch++;
    int missing = 0;
    for (int k = 0; k < taughtPathKeyCount; k++) missing += taughtPathKeys[k].number < 0;
    writeLog("taught_paths_read", "file=%s chunks=%d units=%d missing_paths=%d dropped=%d bad=%d player=%d", SAVE_FILE_NAMES[kind], count,
             taughtPathHolderCount, missing, dropped, bad, player);
}

// ---- LAN unit records: entries 26..28 (item_slot_net.h) -----------------------------------------
static struct { int unit; unsigned hash; } taughtNetEntry = {-1, 0};

static int putUnitTaughtPathEntries(int unit) {
    settleUpgradedUnit();
    int n = unitTaughtPathCount(unit);
    if (!n) return 0;
    for (int i = 0; i < n; i++) {
        const TaughtPath *t = &unitTaughtPaths[unit].list[i];
        unsigned hash = taughtPathKeys[t->key].hash;
        unsigned halves[3] = {hash & 0xffff, hash >> 16, t->level | (unsigned)(t->learned | t->removed << 4 | t->kept << 5) << 8};
        for (int f = 0; f < 3; f++) {
            itemNetPutByte(TAUGHT_NET_FIRST_INDEX + f);
            itemNetPutByte((int)(halves[f] & 0xff));
            itemNetPutByte((int)(halves[f] >> 8));
        }
    }
    writeLog("taught_paths_net_sent", "unit=%d paths=%d", unit, n);
    return n * 3;
}

static void getUnitTaughtPathEntry(int unit, int index, unsigned half) {
    int field = index - TAUGHT_NET_FIRST_INDEX;
    if (field == 0) taughtNetEntry.unit = unit, taughtNetEntry.hash = half;
    if (unit < 0 || taughtNetEntry.unit != unit || field < 1) return;
    if (field == 1) {
        taughtNetEntry.hash |= half << 16;
        return;
    }
    taughtNetEntry.unit = -1;
    int k = taughtPathKeyByHash(taughtNetEntry.hash);
    for (int p = 1; k < 0 && p < spellPathTableSize(); p++) {
        int key = taughtPathKeyOf(p);
        if (key >= 0 && taughtPathKeys[key].hash == taughtNetEntry.hash) k = key;
    }
    TaughtPath t = {(short)k, (unsigned char)(half & 0xff), (unsigned char)(half >> 12 & 1), (unsigned char)(half >> 8 & 15), (unsigned char)(half >> 13 & 1)};
    if (k < 0 || t.level > TAUGHT_LEVEL_MAX || t.learned > TAUGHT_LEVEL_MAX) {
        writeLogWarning("taught_paths_net_read", "reason=%s unit=%d hash=%08x", k < 0 ? "unknown_path" : "bad_value", unit, taughtNetEntry.hash);
        return;
    }
    if (!ensureTaughtPathStore() || !setTaughtPath(unit, t)) return;
    writeLog("taught_paths_net_read", "unit=%d path=%.32s level=%d", unit, taughtPathKeys[k].name, t.level);
}

// ---- Battle replays: C5RP after the replay's records (item_slot_replay.h) -----------------------
typedef struct { int unit; TaughtPath path; } ReplayTaughtPath;
static ReplayTaughtPath *replayTaughtPaths;
static int replayTaughtPathCount, replayTaughtPathCapacity;
static int *replayTaughtUnits, replayTaughtUnitCount, replayTaughtUnitCapacity;

static int writeReplayTaughtPaths(FILE *file) {
    settleUpgradedUnit();
    if (!anyTaughtPaths()) return 0;
    SaveBuffer payload = {0};
    startTaughtPathsPayload(&payload);
    int units = 0;
    for (int i = 0; i < taughtPathHolderCount; i++)
        if (replayWritesUnit(taughtPathHolders[i])) addTaughtPathsUnit(&payload, taughtPathHolders[i]), units++;
    saveBufferInt(&payload, -1);
    int ok = units && writeReplayChunk(file, REPLAY_PATHS_TAG, &payload);
    if (units) writeLog("taught_paths_replay_written", "ok=%d units=%d bytes=%zu", ok, units, payload.size);
    free(payload.bytes);
    return ok;
}

static void keepReplayTaughtPaths(int unit, const TaughtPath *entries, int count) {
    if (!growList((void **)&replayTaughtPaths, &replayTaughtPathCapacity, replayTaughtPathCount + count, sizeof replayTaughtPaths[0])) {
        writeLogError("taught_paths_replay_read", "reason=out_of_memory unit=%d", unit);
        return;
    }
    for (int i = 0; i < count; i++) replayTaughtPaths[replayTaughtPathCount++] = (ReplayTaughtPath){unit, entries[i]};
}

static void readReplayTaughtPaths(const unsigned char *file, size_t size) {
    replayTaughtPathCount = 0;
    const unsigned char *at = NULL;
    int bytes = 0, dropped = 0;
    if (findReplayChunk(file, size, REPLAY_PATHS_TAG, &at, &bytes) <= 0) return;
    if (!readTaughtPathsPayload(at, bytes, NULL, &dropped)) {
        writeLogWarning("taught_paths_replay_read", "reason=bad_chunk bytes=%d", bytes);
        return;
    }
    readTaughtPathsPayload(at, bytes, keepReplayTaughtPaths, &dropped);
    writeLog("taught_paths_replay_read", "read=%d dropped=%d", replayTaughtPathCount, dropped);
}

static void giveReplayUnitTaughtPaths(int unit) {
    int given = 0;
    for (int i = 0; i < replayTaughtPathCount; i++)
        if (replayTaughtPaths[i].unit == unit && installTaughtPaths()) given += setTaughtPath(unit, replayTaughtPaths[i].path);
    if (!given) return;
    if (!growList((void **)&replayTaughtUnits, &replayTaughtUnitCapacity, replayTaughtUnitCount + 1, sizeof *replayTaughtUnits)) {
        writeLogError("taught_paths_replay_given", "reason=out_of_memory unit=%d", unit);
        clearUnitTaughtPaths(unit);
        return;
    }
    replayTaughtUnits[replayTaughtUnitCount++] = unit;
}

static void endReplayTaughtPaths(void) {
    for (int i = 0; i < replayTaughtUnitCount; i++) clearUnitTaughtPaths(replayTaughtUnits[i]);
    replayTaughtUnitCount = replayTaughtPathCount = 0;
}
