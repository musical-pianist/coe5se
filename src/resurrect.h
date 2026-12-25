#pragma once

#define RESURRECT_WORD      "resurrect"
#define RESURRECT_CASTS_MAX 8

static unsigned char *ritualResurrects;

static int ritualHasResurrect(int ritual) {
    return ritualResurrects && ritual >= 0 && ritual < RITUAL_SLOT_CAP && ritualResurrects[ritual];
}

static int anyRitualResurrects(void) {
    for (int r = 0; ritualResurrects && r < RITUAL_SLOT_CAP; r++)
        if (ritualResurrects[r]) return 1;
    return 0;
}

// ---- The word -----------------------------------------------------------------------------------
static void resurrectLine(const char *args, int mod, int level) {
    if (level != 2) return;
    int ritual = G32(RVA_RITUAL_CURRENT);
    if (ritual < 0 || ritual >= ritualSlotCount()) {
        refuseC5mLine(RESURRECT_WORD, spellModName(mod), "no_ritual", "line=%d", G32(RVA_MOD_LINE));
        return;
    }
    if (!ritualResurrects && !(ritualResurrects = calloc(RITUAL_SLOT_CAP, 1))) {
        refuseC5mLine(RESURRECT_WORD, spellModName(mod), "out_of_memory", "line=%d", G32(RVA_MOD_LINE));
        return;
    }
    ritualResurrects[ritual] = (unsigned char)abilityWordValue(args, 1);
}

static int copyResurrect(int source, int target) {
    if (!ritualResurrects || source < 0 || source >= RITUAL_SLOT_CAP || target < 0 || target >= RITUAL_SLOT_CAP) return 1;
    ritualResurrects[target] = ritualResurrects[source];
    return 1;
}

static void resurrectBeforePass(int level) {
    if (level != 2) return;
    if (ritualResurrects) memset(ritualResurrects, 0, RITUAL_SLOT_CAP);
}

// ---- The cast -----------------------------------------------------------------------------------
static int resurrectCasts[RESURRECT_CASTS_MAX];
static int resurrectCastDepth;

static int resurrectCasting(void) {
    return resurrectCastDepth > 0 && resurrectCastDepth <= RESURRECT_CASTS_MAX && resurrectCasts[resurrectCastDepth - 1];
}

static int ritualResurrectsSummons(int ritual) {
    if (!ritualHasResurrect(ritual)) return 0;
    unsigned char *record = ritualWordRecord(ritual);
    for (int s = 0; s < RITUAL_FX_MAX && ritualWordEffect(record, s)[0]; s++)
        if (ritualWordEffect(record, s)[0] == RITUAL_FX_SUMMONING || ritualWordEffect(record, s)[0] == RITUAL_FX_FARSUMMON) return 1;
    return 0;
}

static ExecuteRitualFn nextResurrectExecute;
static long long resurrectExecuteRitual(int unit, int ritual, int x, int y, int percent, int pay) {
    ExecuteRitualFn next = nextResurrectExecute ? nextResurrectExecute : executeRitualGame;
    int depth = resurrectCastDepth++;
    if (depth < RESURRECT_CASTS_MAX) resurrectCasts[depth] = ritualResurrectsSummons(ritual);
    long long result = next(unit, ritual, x, y, percent, pay);
    resurrectCastDepth--;
    return result;
}

// ---- The unit -----------------------------------------------------------------------------------
typedef int (*UniqueSummonAllowedFn)(int summoner, int unit);
typedef int (*NewCommanderFn)(int x, int y, int player, int monster);
typedef int (*SummonToUnitFn)(int summoner, const char *name, int control, int count, int failplayer);
typedef int (*SummonAtSquareFn)(int summoner, const char *name, int count, int player, int x, int y);
static UniqueSummonAllowedFn uniqueSummonAllowedGame;
static SummonToUnitFn summonToUnitGame;
static SummonAtSquareFn summonAtSquareGame;
static struct {
    int (*findMonster)(const char *name, int random);
    int (*maxHp)(int unit);
    int (*noCommander)(int unit);
    int (*aiSkip)(int unit);
    int (*dropItemsAt)(int x, int y, int message);
    void (*flushCaches)(int unit);
    void (*sendUnits)(int player, int count, const int *units);
    void (*clearBenefits)(int unit);
    int (*playerLedBy)(int commander);
    NewCommanderFn newCommander;
} resurrectGame;

static struct {
    int unit, lent, summoner;
    unsigned long long state;
} resurrecting = {-1, -1, -1, 0};
static int resurrectSummoning;
static int resurrectDrawn = -1;

#define RESURRECT_STATE_ENDS (UNIT_INSANE | UNIT_STATE_ROUND_16 | UNIT_STATE_TAGALONG | UNIT_STATE_FLYING_OVER_WATER | UNIT_AI_GUARD | \
                              UNIT_STATE_REMOVE_AFTER_BATTLE | UNIT_STATE_SPREAD_COLLAPSE | UNIT_AI_SAILOR)

static unsigned long long *resurrectUnitState(int unit) { return (unsigned long long *)(gameBase + RVA_UNITS + (size_t)unit * UNIT_SIZE); }

static int resurrectWiped(int unit) { return (*resurrectUnitState(unit) & UNIT_STATE_BATTLE_SUMMON) != 0; }

static int resurrectUnitHp(int unit) { return (short)G16(RVA_UNIT_HP + (size_t)unit * UNIT_SIZE); }
static int resurrectUnitPlayer(int unit) { return (short)G16(RVA_UNIT_PLAYER + (size_t)unit * UNIT_SIZE); }

static int resurrectCommanderOf(int unit) {
    int last = G32(RVA_LAST_COMMANDER);
    for (int c = 0; c <= last && c < COMMANDER_TABLE_MAX; c++)
        if (G32(RVA_COMMANDERS + (size_t)c * COMMANDER_SIZE) == unit) return c;
    return -1;
}

typedef struct {
    int index, shift, xor;
} ResurrectDice;
static ResurrectDice readResurrectDice(void) { return (ResurrectDice){G32(RVA_RANDOM_INDEX), G32(RVA_RANDOM_SHIFT), G32(RVA_RANDOM_XOR)}; }
static void putResurrectDice(ResurrectDice dice) {
    G32(RVA_RANDOM_INDEX) = dice.index, G32(RVA_RANDOM_SHIFT) = dice.shift, G32(RVA_RANDOM_XOR) = dice.xor;
}

static int resurrectDeadUnique(const char *name, int *monster) {
    if (!resurrectCasting() || !name) return -1;
    ResurrectDice dice = readResurrectDice();
    *monster = resurrectGame.findMonster(name, 1);
    putResurrectDice(dice);
    if (*monster < 0 || monsterAbility(*monster, MONSTER_ABILITY_UNIQUE) < 1) return -1;
    int unit = uniqueGroupSearch(*monster, -1);
    return unit >= 0 && resurrectUnitHp(unit) <= 0 ? unit : -1;
}

static int resurrectLendRecord(int unit) {
    for (int c = 0; c < COMMANDER_TABLE_MAX; c++) {
        if (G32(RVA_COMMANDERS + (size_t)c * COMMANDER_SIZE) != -1) continue;
        G32(RVA_COMMANDERS + (size_t)c * COMMANDER_SIZE) = unit;
        if (c > G32(RVA_LAST_COMMANDER)) G32(RVA_LAST_COMMANDER) = c;
        return c;
    }
    return -1;
}

static void resurrectReturnRecord(void) {
    if (resurrecting.lent < 0) return;
    int unit = resurrecting.unit, summoner = resurrecting.summoner, follows = -1;
    G32(RVA_COMMANDERS + (size_t)resurrecting.lent * COMMANDER_SIZE) = -1;
    resurrecting.lent = -1;
    if (resurrectUnitHp(unit) > 0 && summoner >= 0 && summoner < UNIT_TABLE_MAX && resurrectUnitPlayer(summoner) == resurrectUnitPlayer(unit) &&
        !resurrectGame.noCommander(unit) && !resurrectGame.aiSkip(unit))
        follows = resurrectCommanderOf(summoner);
    G32(RVA_UNIT_LEADER + (size_t)unit * UNIT_SIZE) = follows;
}

static void resurrectLeaveItems(int unit) {
    int held = 0;
    for (int p = 0; p < ITEM_POSITION_MAX; p++) held += unitItemAt(unit, p) >= 0;
    if (!held) return;
    groundUnitKeptItems(unit, "unique_resurrected");
    int x = G32(RVA_UNIT_X + (size_t)unit * UNIT_SIZE), y = G32(RVA_UNIT_X + 4 + (size_t)unit * UNIT_SIZE);
    int given = x >= 0 && y >= 0 ? resurrectGame.dropItemsAt(x, y, 1) : 0;
    for (int p = 0; p < ITEM_POSITION_MAX; p++)
        if (unitItemAt(unit, p) >= 0) setUnitItemAt(unit, p, -1);
    writeLog("resurrect_items_left", "unit=%d held=%d given=%d x=%d y=%d", unit, held, given, x, y);
}

static int resurrectReady(int unit, int monster, int summoner, int madeNew) {
    size_t at = (size_t)unit * UNIT_SIZE;
    int commander = resurrectCommanderOf(unit), lent = commander < 0 ? resurrectLendRecord(unit) : -1;
    if (commander < 0 && lent < 0) {
        writeLogError("resurrect_skipped", "unit=%d reason=no_free_commander_record", unit);
        return 0;
    }
    resurrecting.unit = unit, resurrecting.lent = lent, resurrecting.summoner = summoner;
    resurrecting.state = *resurrectUnitState(unit);
    if (!madeNew) {
        resurrectLeaveItems(unit);
        resurrectGame.clearBenefits(unit);
        *resurrectUnitState(unit) &= ~(unsigned long long)RESURRECT_STATE_ENDS;
    }
    G32(RVA_UNIT_LEADER + at) = -1;
    if (commander >= 0)
        for (int u = 0, last = G32(RVA_UNIT_COUNT); u <= last && u < UNIT_TABLE_MAX; u++)
            if (G32(RVA_UNIT_LEADER + (size_t)u * UNIT_SIZE) == commander) G32(RVA_UNIT_LEADER + (size_t)u * UNIT_SIZE) = -1;
    G16(RVA_UNIT_MONSTER + at) = (short)monster;
    return 1;
}

static int resurrectDone(int unit, int was, const char *by, int madeNew, int result) {
    size_t at = (size_t)unit * UNIT_SIZE;
    resurrectReturnRecord();
    resurrecting.unit = resurrecting.summoner = -1;
    int back = resurrectUnitHp(unit) > 0, monster = (short)G16(RVA_UNIT_MONSTER + at);
    if (back) resurrectGame.flushCaches(unit);
    else G16(RVA_UNIT_MONSTER + at) = (short)was, *resurrectUnitState(unit) = resurrecting.state;
    writeLog("resurrected", "unit=%d monster=%d was=%d by=%s commander=%d back=%d result=%d as_new=%d", unit, monster, was, by,
             resurrectCommanderOf(unit), back, result, madeNew);
    return result;
}

// ---- The summons -------------------------------------------------------------------------------
static int resurrectUniqueAllowed(int summoner, int unit) {
    if (resurrectCasting() && summoner >= 0 && unit >= 0 && unit <= G32(RVA_UNIT_COUNT) && unit < UNIT_TABLE_MAX && resurrectUnitHp(unit) <= 0)
        return 1;
    return uniqueSummonAllowedGame(summoner, unit);
}

static void resurrectSendUnits(int player, int count, const int *units) {
    resurrectReturnRecord();
    resurrectGame.sendUnits(player, count, units);
}

static int resurrectDrawUnit(const char *name, int random) {
    int monster = resurrectGame.findMonster(name, random);
    if (resurrectDrawn < 0 || monster < 0 || monster == resurrectDrawn || monsterAbility(monster, MONSTER_ABILITY_UNIQUE) < 1) return monster;
    int unit = uniqueGroupSearch(monster, -1);
    if (unit < 0 || resurrectUnitHp(unit) > 0 || resurrectWiped(unit)) return monster;
    writeLog("resurrect_draw_changed", "unit=%d monster=%d to=%d", unit, monster, resurrectDrawn);
    return resurrectDrawn;
}

static int resurrectRunSummon(int summoner, const char *name, int control, int count, int failplayer) {
    resurrectSummoning++;
    int result = summonToUnitGame(summoner, name, control, count, failplayer);
    resurrectSummoning--;
    resurrectDrawn = -1;
    return result;
}

static int resurrectSummonToUnit(int summoner, const char *name, int control, int count, int failplayer) {
    ResurrectDice dice = readResurrectDice();
    int monster = -1, unit = resurrectDeadUnique(name, &monster), madeNew = unit >= 0 && resurrectWiped(unit);
    resurrectDrawn = monster;
    if (unit < 0) return resurrectRunSummon(summoner, name, control, count, failplayer);
    if (madeNew && count != COMMANDER_SUMMON_COUNT) {
        int result = resurrectRunSummon(summoner, name, control, count, failplayer);
        writeLog("resurrect_made_new", "unit=%d monster=%d by=summon result=%d", unit, monster, result);
        return result;
    }
    if (madeNew) {
        size_t by = (size_t)summoner * UNIT_SIZE;
        int valid = summoner >= 0 && summoner < UNIT_TABLE_MAX && resurrectUnitPlayer(summoner) >= 0 && G32(RVA_UNIT_X + by) >= 0;
        int c = valid ? resurrectGame.newCommander(G32(RVA_UNIT_X + by), G32(RVA_UNIT_X + 4 + by), resurrectUnitPlayer(summoner), monster) : -1;
        if (c < 0) {
            writeLogError("resurrect_skipped", "unit=%d reason=no_new_commander", unit);
            return -1;
        }
        unit = G32(RVA_COMMANDERS + (size_t)c * COMMANDER_SIZE);
        G16(RVA_UNIT_HP + (size_t)unit * UNIT_SIZE) = 0;
    }
    int was = (short)G16(RVA_UNIT_MONSTER + (size_t)unit * UNIT_SIZE);
    if (!resurrectReady(unit, monster, summoner, madeNew)) return -1;
    putResurrectDice(dice);
    return resurrectDone(unit, was, "summon", madeNew, resurrectRunSummon(summoner, name, control, COMMANDER_SUMMON_COUNT, failplayer));
}

static int resurrectSummonAtSquare(int summoner, const char *name, int count, int player, int x, int y) {
    int monster = -1, unit = resurrectDeadUnique(name, &monster), was = unit < 0 ? -1 : (short)G16(RVA_UNIT_MONSTER + (size_t)unit * UNIT_SIZE);
    if (unit < 0) return summonAtSquareGame(summoner, name, count, player, x, y);
    if (resurrectWiped(unit)) {
        int made = summonAtSquareGame(summoner, name, count, player, x, y);
        writeLog("resurrect_made_new", "unit=%d monster=%d by=farsummon result=%d", unit, monster, made);
        return made;
    }
    if (!resurrectReady(unit, monster, -1, 0)) return -1;
    int result = resurrectDone(unit, was, "farsummon", 0, summonAtSquareGame(summoner, name, FAR_SUMMON_COMMANDER, player, x, y));
    int sender = summoner >= 0 && summoner < UNIT_TABLE_MAX ? resurrectUnitPlayer(summoner) : -1;
    if (resurrectUnitHp(unit) > 0) resurrectGame.sendUnits(sender >= 0 ? sender : player, 1, &unit);
    return result;
}

static int resurrectFarNewCommander(int x, int y, int player, int monster) {
    int unit = resurrecting.unit, c = unit < 0 || resurrectUnitHp(unit) > 0 ? -1 : resurrectCommanderOf(unit);
    if (c < 0) return resurrectGame.newCommander(x, y, player, monster);
    size_t at = (size_t)unit * UNIT_SIZE;
    G32(RVA_UNIT_X + at) = x, G32(RVA_UNIT_X + 4 + at) = y;
    G16(RVA_UNIT_PLAYER + at) = (short)player;
    G16(RVA_UNIT_HP + at) = (short)resurrectGame.maxHp(unit);
    return c;
}

// ---- The commander's record ---------------------------------------------------------------------
static int resurrectKeptRecord(int unit) {
    if (unit < 0 || unit >= UNIT_TABLE_MAX || resurrectSummoning || resurrectWiped(unit)) return -1;
    int monster = (short)G16(RVA_UNIT_MONSTER + (size_t)unit * UNIT_SIZE);
    if (monster < 0 || monsterAbility(monster, MONSTER_ABILITY_UNIQUE) < 1 || !anyRitualResurrects()) return -1;
    return resurrectCommanderOf(unit);
}

static void resurrectKeepRecord(int unit, int commander, const char *by) {
    G32(RVA_COMMANDERS + (size_t)commander * COMMANDER_SIZE) = unit;
    int led = resurrectGame.playerLedBy(commander);
    if (led >= 0) PSLOT32(RVA_PLAYER_LEADER, led, PLAYER_BLOCK_SIZE) = -1;
    writeLog("resurrect_record_kept", "unit=%d commander=%d by=%s", unit, commander, by);
}

static uint64_t (*nextResurrectRemoveUnit)(uint64_t unit);
static uint64_t resurrectRemoveUnitHook(uint64_t unit) {
    int commander = resurrectKeptRecord((int)unit);
    uint64_t result = nextResurrectRemoveUnit(unit);
    if (commander >= 0) resurrectKeepRecord((int)unit, commander, "removed");
    return result;
}

// @platform-split resurrect_records: Windows wraps SITE_SUBTRACT_UNIT_HP (the meteor), Mac step-hooks the meteor's and the unswallowing's own copies
#ifndef __APPLE__
static uint64_t (*nextResurrectSubtractHp)(uint64_t unit, uint64_t damage);
static uint64_t resurrectSubtractHpHook(uint64_t unit, uint64_t damage) {
    int commander = resurrectKeptRecord((int)unit);
    uint64_t result = nextResurrectSubtractHp(unit, damage);
    if (commander >= 0 && resurrectUnitHp((int)unit) <= 0) resurrectKeepRecord((int)unit, commander, "meteor");
    return result;
}
#else
static const struct { unsigned int rva; int recordReg, unitReg; const char *name, *by; } resurrectStoresMac[] = {
    {RVA_UNSWALLOW_COMMANDER_STORE, 9, 24, "resurrect_unswallow", "unswallowed"},
    {RVA_METEOR_COMMANDER_STORE, 21, 26, "resurrect_meteor", "meteor"},
};
#define RESURRECT_STORES_MAC (int)(sizeof resurrectStoresMac / sizeof resurrectStoresMac[0])
static StepHook resurrectStoreHooksMac[RESURRECT_STORES_MAC];

static void resurrectStoreStepMac(StepContext *ctx, const StepHook *hook) {
    int i = (int)(hook - resurrectStoreHooksMac), unit = (int)(uint32_t)ctx->x[resurrectStoresMac[i].unitReg];
    int commander = resurrectKeptRecord(unit);
    *(int *)(uintptr_t)ctx->x[resurrectStoresMac[i].recordReg] = -1;
    if (commander >= 0) resurrectKeepRecord(unit, commander, resurrectStoresMac[i].by);
}
#endif

static int installResurrectRecords(int *parts) {
    int ok = wrapSite(SITE_REMOVE_UNIT, (void *)resurrectRemoveUnitHook, (void **)&nextResurrectRemoveUnit);
    *parts = 1;
#ifndef __APPLE__
    *parts += 1;
    ok += wrapSite(SITE_SUBTRACT_UNIT_HP, (void *)resurrectSubtractHpHook, (void **)&nextResurrectSubtractHp);
#else
    *parts += RESURRECT_STORES_MAC;
    for (int i = 0; i < RESURRECT_STORES_MAC; i++) {
        resurrectStoreHooksMac[i].handler = resurrectStoreStepMac;
        ok += putStepHookMac(resurrectStoresMac[i].rva, &resurrectStoreHooksMac[i], resurrectStoresMac[i].name, 1);
    }
#endif
    return ok;
}

// ---- Startup -----------------------------------------------------------------------------------
static int pointResurrectCalls(const CorpseCall *calls, int count) {
    int ok = 0;
#ifndef __APPLE__
    unsigned char *stubs = allocNear(gameBase + RVA_SUMMON_TO_UNIT);
    if (!stubs) {
        writeLog("hook_skipped", "site=resurrect reason=no_near_page");
        return 0;
    }
    makePagesReadExecute(stubs, 0x1000);
    for (int i = 0; i < count; i++)
        ok += redirectCall(calls[i].callRva, calls[i].targetRva, stubs + CORPSE_STUB_SIZE * i, calls[i].hook, calls[i].name, NULL);
#else
    unsigned char *trampoline = NULL;
    for (int i = 0; i < count; i++) {
        unsigned char *call = gameBase + calls[i].callRva;
        if (!i || calls[i].hook != calls[i - 1].hook) trampoline = newTrampoline(calls[i].hook);
        uint32_t word = trampoline && blTarget(call) == gameBase + calls[i].targetRva ? blTo(call, trampoline) : 0;
        if (word && writeGameCode(call, &word, 4)) ok++;
        else writeLog("hook_skipped", "site=%s reason=%s", calls[i].name, word ? "code_unwritable" : "not_the_expected_call_or_no_padding");
    }
#endif
    return ok;
}

static void resurrectInit(void) {
    int word = apiAddModCommand("resurrect", resurrectLine), cast = 0, entries = 0, calls = 0, records = 0, recordParts = 1;
    resurrectGame.findMonster = GAME_FN(int (*)(const char *, int), RVA_FIND_MONSTER);
    resurrectGame.maxHp = GAME_FN(int (*)(int), RVA_UNIT_MAX_HP);
    resurrectGame.noCommander = GAME_FN(int (*)(int), RVA_UNIT_NO_COMMANDER_FLAG);
    resurrectGame.aiSkip = GAME_FN(int (*)(int), RVA_UNIT_AI_SKIP);
    resurrectGame.dropItemsAt = GAME_FN(int (*)(int, int, int), RVA_DROP_UNIT_ITEMS_AT);
    resurrectGame.flushCaches = GAME_FN(void (*)(int), RVA_UNIT_FLUSH_CACHES);
    resurrectGame.sendUnits = GAME_FN(void (*)(int, int, const int *), RVA_NET_SEND_UNITS);
    resurrectGame.clearBenefits = GAME_FN(void (*)(int), RVA_UNIT_CLEAR_BENEFITS);
    resurrectGame.playerLedBy = GAME_FN(int (*)(int), RVA_PLAYER_LED_BY);
    resurrectGame.newCommander = GAME_FN(NewCommanderFn, RVA_NEW_COMMANDER);
    uniqueSummonAllowedGame = GAME_FN(UniqueSummonAllowedFn, RVA_UNIQUE_SUMMON_ALLOWED);
    static const CorpseCall CALLS[] = {
        {RVA_SUMMON_TO_UNIT_ALLOWED_CALL, RVA_UNIQUE_SUMMON_ALLOWED, (void *)resurrectUniqueAllowed, "resurrect_summon_allowed"},
        {RVA_STRING_PICK_ALLOWED_CALL, RVA_UNIQUE_SUMMON_ALLOWED, (void *)resurrectUniqueAllowed, "resurrect_pick_allowed"},
        {RVA_SUMMON_TO_UNIT_SEND_CALL, RVA_NET_SEND_UNITS, (void *)resurrectSendUnits, "resurrect_summon_send"},
        {RVA_SUMMON_TO_UNIT_FAIL_SEND_CALL, RVA_NET_SEND_UNITS, (void *)resurrectSendUnits, "resurrect_summon_fail_send"},
        {RVA_SUMMON_TO_UNIT_DRAW_CALL, RVA_FIND_MONSTER, (void *)resurrectDrawUnit, "resurrect_summon_draw"},
        {RVA_FAR_SUMMON_NEW_COMMANDER_CALL, RVA_NEW_COMMANDER, (void *)resurrectFarNewCommander, "resurrect_far_commander"},
    };
    int count = (int)(sizeof CALLS / sizeof CALLS[0]);
    if (checkGameFunction("resurrect_check", "")) {
        calls = pointResurrectCalls(CALLS, count);
        struct { unsigned int rva; void *hook; void **game; } hooks[] = {
            {RVA_SUMMON_TO_UNIT, (void *)resurrectSummonToUnit, (void **)&summonToUnitGame},
            {RVA_SUMMON_AT_SQUARE, (void *)resurrectSummonAtSquare, (void **)&summonAtSquareGame},
        };
        for (int i = 0; calls == count && i < 2; i++) {
            void *target = gameBase + hooks[i].rva;
            entries += fanpatchHookCreate(target, hooks[i].hook, hooks[i].game) && fanpatchHookEnable(target, 1);
        }
        cast = entries == 2 && wrapSite(SITE_EXECUTE_RITUAL, (void *)resurrectExecuteRitual, (void **)&nextResurrectExecute);
        if (cast) records = installResurrectRecords(&recordParts);
    }
    writeResultLog(word && cast && entries == 2 && calls == count && records == recordParts, "resurrect_installed",
                   "word=%d cast=%d entries=%d of 2 calls=%d of %d records=%d of %d", word, cast, entries, calls, count, records, recordParts);
}
