// @platform-split battle_replays: Windows redirects the aftermath crc, preeofrt crc, eof crc and replay fight calls through stubs in a near page, Mac through trampolines
#pragma once

#define REPLAY_END_VERSION 1
#define REPLAY_NOTICE_MODS_MAX 6

// ---- The fight's end --------------------------------------------------------------------------------
typedef struct { int crc, winner, scriptCalls, scriptReads; } BattleEnd;

static int battleEofCrc, battleEofCrcSeen;
static int battleAftermathSeen;
static int battleScriptCalls;
static int battleScriptReads;
static char battleScriptMods[REPLAY_NOTICE_MODS_MAX][MOD_NAME_MAX];
static int battleScriptModCount, battleScriptModsLeft;

static int siteReadsNumber(CallSite site) {
    static const CallSite SITES_READ[] = {
        SITE_UNIT_STRENGTH_BONUS, SITE_UNIT_MORALE, SITE_UNIT_MR, SITE_UNIT_BATTLE_RANK, SITE_UNIT_MAX_HP, SITE_UNIT_PATH_BONUS, SITE_UNIT_BLINDNESS,
        SITE_UNIT_INCAPACITATED, SITE_UNIT_FIRE_RESISTANCE, SITE_UNIT_ARMOR, SITE_UNIT_TRAIT_FLAGS, SITE_UNIT_MOVE_FLAGS, SITE_UNIT_BATTLE_STRENGTH,
        SITE_UNIT_STATE_FLAGS, SITE_UNIT_PATH_LEVEL, SITE_UNIT_VISIBLE_TO, SITE_COMMANDER_MOVE_FLAGS, SITE_COMMANDER_BATTLE_STRENGTH,
        SITE_SQUARE_BATTLE_STRENGTH, SITE_UNIT_RETURNS, SITE_AI_COUNT_CITADELS};
    for (int i = 0; i < (int)(sizeof SITES_READ / sizeof SITES_READ[0]); i++)
        if (SITES_READ[i] == site) return 1;
    return 0;
}

static void noteBattleScriptCall(const LuaScript *s) {
    if (!luaBattleCodeNow() || !s) return;
    if (netRoleNow() != NET_ROLE_SINGLE && modClassNow(s->mod) != LUA_CLASS_CONTENT) return;
    if (siteReadsNumber(luaRunningSite)) battleScriptReads++;
    else battleScriptCalls++;
    for (int i = 0; i < battleScriptModCount; i++)
        if (!strcmp(battleScriptMods[i], s->mod)) return;
    if (battleScriptModCount == REPLAY_NOTICE_MODS_MAX) {
        battleScriptModsLeft++;
        return;
    }
    snprintf(battleScriptMods[battleScriptModCount++], MOD_NAME_MAX, "%s", s->mod);
}

static void startBattleRecord(int seed, int x, int y) {
    startLuaBattle(seed, x, y);
    battleEofCrcSeen = 0;
    battleAftermathSeen = 0;
    battleScriptCalls = battleScriptReads = 0;
    battleScriptModCount = battleScriptModsLeft = 0;
}

static void buildBattleEnd(SaveBuffer *b, const BattleEnd *end) {
    saveBufferInt(b, REPLAY_END_VERSION);
    saveBufferInt(b, end->crc);
    saveBufferInt(b, end->winner);
    saveBufferInt(b, end->scriptCalls);
    saveBufferInt(b, end->scriptReads);
}

static int readBattleEnd(const unsigned char *payload, int size, BattleEnd *end) {
    SaveCursor c = {payload, payload + size, 0};
    int version = saveCursorInt(&c);
    end->crc = saveCursorInt(&c), end->winner = saveCursorInt(&c), end->scriptCalls = saveCursorInt(&c);
    end->scriptReads = c.at < c.end ? saveCursorInt(&c) : 0;
    return !c.failed && version == REPLAY_END_VERSION;
}

static int battleEndsDiffer(const BattleEnd *host, const BattleEnd *replay) {
    return host->crc != replay->crc || host->winner != replay->winner;
}

typedef enum { REPLAY_END_NO_RECORD, REPLAY_END_NO_END_CRC, REPLAY_END_LEFT_EARLY, REPLAY_END_MATCH, REPLAY_END_DIFFERS } ReplayEndResult;
static const char *const REPLAY_END_RESULT_WORDS[] = {"no_record", "no_end_crc", "left_early", "match", "differs"};

static ReplayEndResult compareReplayEnd(int recorded, int endCrcSeen, int stoppedEarly, const BattleEnd *host, const BattleEnd *replay) {
    if (!recorded) return REPLAY_END_NO_RECORD;
    if (!endCrcSeen) return REPLAY_END_NO_END_CRC;
    if (stoppedEarly) return REPLAY_END_LEFT_EARLY;
    return battleEndsDiffer(host, replay) ? REPLAY_END_DIFFERS : REPLAY_END_MATCH;
}

static int replayDiffersNoticeDue(ReplayEndResult result, const BattleEnd *host, int replayMods) {
    return result == REPLAY_END_DIFFERS && (host->scriptCalls || host->scriptReads || replayMods);
}

// ---- The trailer the host's fight adds ----------------------------------------------------------------
static char battleReplayWrittenPath[2600];

static void noteBattleReplayWritten(const char *path) {
    if (strlen(path) >= sizeof battleReplayWrittenPath) {
        writeLogWarning("replay_trailer_written", "ok=0 reason=path_too_long");
        battleReplayWrittenPath[0] = '\0';
        return;
    }
    snprintf(battleReplayWrittenPath, sizeof battleReplayWrittenPath, "%s", path);
}

static int replayCarriesScripts(void) {
    for (int i = 0; i < luaScriptCount; i++)
        if (!luaScripts[i]->retired && !luaScripts[i]->dead) return 1;
    return 0;
}

static void writeReplayScriptStore(FILE *file) {
    SaveBuffer payload = {0};
    int refused = 0, mods = writeGameDataPayload(&payload, -1, &refused);
    if (writeReplayChunk(file, REPLAY_STORE_TAG, &payload)) writeLog("replay_store_written", "mods=%d bytes=%zu refused=%d", mods, payload.size, refused);
    free(payload.bytes);
}

static void appendBattleEnd(int winner) {
    if (!battleReplayWrittenPath[0]) return;
    if (!battleEofCrcSeen) {
        writeLogWarning("replay_end_written", "ok=0 reason=no_end_crc");
        battleReplayWrittenPath[0] = '\0';
        return;
    }
    BattleEnd end = {battleEofCrc, winner, battleScriptCalls, battleScriptReads};
    FILE *file = fopen(battleReplayWrittenPath, "ab");
    battleReplayWrittenPath[0] = '\0';
    if (!file) {
        writeLogError("replay_end_written", "ok=0 reason=no_file");
        return;
    }
    SaveBuffer payload = {0};
    buildBattleEnd(&payload, &end);
    if (writeReplayChunk(file, REPLAY_END_TAG, &payload))
        writeLog("replay_end_written", "crc=%d winner=%d script_calls=%d script_reads=%d", end.crc, end.winner, end.scriptCalls, end.scriptReads);
    free(payload.bytes);
    fclose(file);
}

// ---- The box ----------------------------------------------------------------------------------------
static int replayDiffersDue, replayDiffersShown;
static char replayDiffersText[POPUP_TEXT_SIZE];
#define REPLAY_DIFFERS_TITLE "CoE5SE: Replay differs"

static void replayDiffersMessage(char *text, size_t size, const char (*mods)[MOD_NAME_MAX], int count, int more) {
    size_t n = 0;
    text[0] = '\0';
    appendText(text, size, &n, "Battle replay out of sync.\n\nBattle scripts: ");
    for (int i = 0; i < count; i++) {
        char name[MOD_NAME_MAX];
        luaNoticeName(mods[i], name, sizeof name);
        appendText(text, size, &n, "%s%.60s", i ? ", " : "", name);
    }
    if (!count) appendText(text, size, &n, "none");
    if (more) appendText(text, size, &n, ", +%d", more);
}

static void showReplayDiffersNotice(void) {
    if (!replayDiffersDue || replayDiffersShown || luaCodeRunning) return;
    NetRole role = netRoleNow();
    if (role == NET_ROLE_HOST || role == NET_ROLE_OFFICIAL || (role == NET_ROLE_CLIENT && !netClientInTurn)) return;
    replayDiffersShown = 1;
    writeLog("replay_differs_shown", "role=%d", role);
    okBox(REPLAY_DIFFERS_TITLE, replayDiffersText);
}

// ---- A replay's split copies --------------------------------------------------------------------------
static struct { int *units; int count, capacity; } replaySplitCopies;

static unsigned long long *unitStateAt(int unit) { return (unsigned long long *)GAME_PTR(RVA_UNITS + (size_t)unit * UNIT_SIZE); }

static void holdReplaySplitCopies(void) {
    replaySplitCopies.count = 0;
    if (!*(const unsigned char *)GAME_PTR(RVA_BATTLE_IS_REPLAY)) return;
    for (int unit = 0; unit <= G32(RVA_UNIT_COUNT); unit++) {
        if ((short)G16(RVA_UNIT_HP + (size_t)unit * UNIT_SIZE) <= 0 || !(*unitStateAt(unit) & UNIT_STATE_REMOVE_AFTER_BATTLE)) continue;
        if (!growList((void **)&replaySplitCopies.units, &replaySplitCopies.capacity, replaySplitCopies.count + 1, sizeof(int))) {
            writeLogWarning("replay_split_copy_not_counted", "unit=%d reason=out_of_memory", unit);
            continue;
        }
        replaySplitCopies.units[replaySplitCopies.count++] = unit;
        *unitStateAt(unit) &= ~UNIT_STATE_REMOVE_AFTER_BATTLE;
    }
}

static void removeReplaySplitCopies(void) {
    if (!replaySplitCopies.count) return;
    for (int i = 0; i < replaySplitCopies.count; i++) {
        *unitStateAt(replaySplitCopies.units[i]) |= UNIT_STATE_REMOVE_AFTER_BATTLE;
        ((void (*)(int))siteEntry(SITE_REMOVE_UNIT, GAME_PTR(RVA_REMOVE_UNIT)))(replaySplitCopies.units[i]);
    }
    writeLog("replay_split_copies_counted", "units=%d", replaySplitCopies.count);
    replaySplitCopies.count = 0;
}

// ---- The hooks ----------------------------------------------------------------------------------------
static int splitCopiesCrcHook(int x, int y) {
    int crc = GAME_FN(int (*)(int, int), RVA_BATTLE_CRC)(x, y);
    holdReplaySplitCopies();
    return crc;
}

static int battleEofCrcHook(int x, int y) {
    int crc = GAME_FN(int (*)(int, int), RVA_BATTLE_CRC)(x, y);
    battleEofCrc = crc;
    battleEofCrcSeen = 1;
    removeReplaySplitCopies();
    return crc;
}

static int fightAftermathCrcHook(int x, int y) {
    battleAftermathSeen = 1;
    return GAME_FN(int (*)(int, int), RVA_BATTLE_CRC)(x, y);
}

static u64 (*nextFightTheFight)(u64, u64);
static u64 fightTheFightHook(u64 x, u64 y) {
    startBattleRecord(G32(RVA_BATTLE_SEED), (int)x, (int)y);
    setWallWords();
    u64 winner = nextFightTheFight(x, y);
    appendBattleEnd((int)winner);
    return winner;
}

static int replayFightHook(int x, int y) {
    unsigned char *file = NULL;
    size_t size = 0;
    readReplayFileBytes("battle_replay_read", &file, &size);
    SaveCursor header = {file, file + (file ? size : 0), 0};
    saveCursorInt(&header), saveCursorInt(&header);
    int seed = saveCursorInt(&header);
    startBattleRecord(header.failed ? G32(RVA_BATTLE_SEED) : seed, x, y);
    const unsigned char *payload = NULL;
    int payloadSize = 0, swapped = -1;
    if (file && findReplayChunk(file, size, REPLAY_STORE_TAG, &payload, &payloadSize) > 0) swapped = useReplayGameData(payload, (size_t)payloadSize);
    setWallWords();
    int winner = GAME_FN(int (*)(int, int), RVA_FIGHT_THE_FIGHT)(x, y);
    restoreReplayGameData();
    BattleEnd host = {0}, replay = {battleEofCrcSeen ? battleEofCrc : 0, winner, battleScriptCalls, battleScriptReads};
    int recorded = file && findReplayChunk(file, size, REPLAY_END_TAG, &payload, &payloadSize) > 0 && readBattleEnd(payload, payloadSize, &host);
    ReplayEndResult result = compareReplayEnd(recorded, battleEofCrcSeen, !battleAftermathSeen, &host, &replay);
    int differs = result == REPLAY_END_DIFFERS;
    const char *store = swapped < 0 ? "none" : "used";
    if (differs)
        writeLogWarning("battle_replay_compared", "result=differs reason=ends_differ host_crc=%d replay_crc=%d host_winner=%d replay_winner=%d host_script_calls=%d replay_script_calls=%d host_script_reads=%d replay_script_reads=%d store=%s",
                        host.crc, replay.crc, host.winner, replay.winner, host.scriptCalls, replay.scriptCalls, host.scriptReads, replay.scriptReads, store);
    else
        writeLog("battle_replay_compared", "result=%s host_crc=%d replay_crc=%d host_winner=%d replay_winner=%d host_script_calls=%d replay_script_calls=%d host_script_reads=%d replay_script_reads=%d store=%s", REPLAY_END_RESULT_WORDS[result],
                 host.crc, replay.crc, host.winner, replay.winner, host.scriptCalls, replay.scriptCalls, host.scriptReads, replay.scriptReads, store);
    if (replayDiffersNoticeDue(result, &host, battleScriptModCount) && !replayDiffersDue) {
        replayDiffersDue = 1;
        replayDiffersMessage(replayDiffersText, sizeof replayDiffersText, (const char (*)[MOD_NAME_MAX])battleScriptMods, battleScriptModCount, battleScriptModsLeft);
    }
    free(file);
    return winner;
}

static int redirectBattleCall(unsigned int rva, unsigned int targetRva, void *hook, const char *label) {
#ifdef __APPLE__
    if (blTarget(gameBase + rva) != gameBase + targetRva) {
        writeLog("hook_skipped", "site=%s reason=not_the_expected_call", label);
        return 0;
    }
    unsigned char *trampoline = newTrampoline(hook);
    uint32_t word = trampoline ? blTo(gameBase + rva, trampoline) : 0;
    if (trampoline && writeGameCode(gameBase + rva, &word, 4)) return 1;
    writeLog("hook_skipped", "site=%s reason=%s", label, trampoline ? "code_unwritable" : "no_padding");
    return 0;
#else
    unsigned char *stub = allocNear(gameBase + rva);
    if (!stub) {
        writeLog("hook_skipped", "site=%s reason=no_near_page", label);
        return 0;
    }
    makePagesReadExecute(stub, 0x1000);
    return redirectCall(rva, targetRva, stub, hook, label, NULL);
#endif
}

// ---- The game's drawing in a fight ---------------------------------------------------------------------
#define FIGHT_DRAWING_WAIT(name) \
    static int (*nextFightDrawing##name)(int, int); \
    static int fightDrawing##name(int a, int mode) { \
        int before = markGameDrawing(), id = nextFightDrawing##name(a, mode); \
        gameDrawingFight = before; \
        return id; \
    }
FIGHT_DRAWING_WAIT(Frame)
FIGHT_DRAWING_WAIT(UnitList)
FIGHT_DRAWING_WAIT(Shortcuts)
#undef FIGHT_DRAWING_WAIT
static u64 (*nextFightDrawingCard)(u64, u64, u64, u64, u64, u64, u64, u64);
static u64 fightDrawingCard(u64 a1, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6, u64 a7, u64 a8) {
    int before = markGameDrawing();
    u64 r = nextFightDrawingCard(a1, a2, a3, a4, a5, a6, a7, a8);
    gameDrawingFight = before;
    return r;
}
static int installFightDrawingMarks(const char *owner) {
    const WrapPlace innermost = {.priority = INT_MIN};
    return insertWrap(SITE_BATTLE_WAIT, (void *)fightDrawingFrame, (void **)&nextFightDrawingFrame, innermost, owner, NULL) +
           insertWrap(SITE_BATTLE_UNIT_LIST_WAIT, (void *)fightDrawingUnitList, (void **)&nextFightDrawingUnitList, innermost, owner, NULL) +
           insertWrap(SITE_KEYBOARD_SHORTCUTS_WAIT, (void *)fightDrawingShortcuts, (void **)&nextFightDrawingShortcuts, innermost, owner, NULL) +
           insertWrap(SITE_UNIT_STATS_SCREEN, (void *)fightDrawingCard, (void **)&nextFightDrawingCard, (WrapPlace){.layer = WRAP_LAYER_OUTERMOST}, owner, NULL);
}

static int battleReplayScriptsState;
static void installBattleReplayScripts(void) {
    if (battleReplayScriptsState) return;
    char owner[64];
    moduleFileName((void *)fightTheFightHook, owner, sizeof owner);
    int endCrc = redirectBattleCall(RVA_BATTLE_EOF_CRC_CALL, RVA_BATTLE_CRC, (void *)battleEofCrcHook, "battle_eof_crc");
    int copies = endCrc && redirectBattleCall(RVA_BATTLE_PREEOFRT_CRC_CALL, RVA_BATTLE_CRC, (void *)splitCopiesCrcHook, "split_copies_crc");
    int ok = installItemSlotReplay() + endCrc + copies +
             insertWrap(SITE_BATTLE_RESOLVE, (void *)fightTheFightHook, (void **)&nextFightTheFight, (WrapPlace){.layer = WRAP_LAYER_OUTERMOST}, owner, NULL) +
             redirectBattleCall(RVA_FIGHT_AFTERMATH_CRC_CALL, RVA_BATTLE_CRC, (void *)fightAftermathCrcHook, "fight_aftermath_crc") +
             redirectBattleCall(RVA_REPLAY_FIGHT_CALL, RVA_FIGHT_THE_FIGHT, (void *)replayFightHook, "replay_fight");
    battleReplayScriptsState = ok == 6 ? 1 : -1;
    writeInstallLog("battle_replay_scripts_installed", ok, 6);
    writeInstallLog("fight_drawing_marked", installFightDrawingMarks(owner), 4);
}
