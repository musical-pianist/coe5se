#pragma once

#define UNIFICATION_WORD "tripleentityrejoin"

// @platform-split unification_find: Windows' loop calls RVA_UNIT_WITH_ABILITY_RANDOM, Mac's RVA_UNIT_WITH_ABILITY_AT with its pick of 1
#ifndef __APPLE__
typedef int (*FindUnitFn)(int owner, int plane, int x, int y, int ability, int lo, int hi);
#else
typedef int (*FindUnitFn)(int owner, int plane, int x, int y, int ability, int lo, int hi, int pick);
#endif
typedef int (*TakeUnitFn)(int caster, int unit, int chance);

static struct {
    int state;
    struct {
        int caster;
        int gathered;
        int x, y;
    } cast;
    int (*random)(int n);
    FindUnitFn find;
    TakeUnitFn take;
    void (*tellNone)(void);
} unification = {.cast = {-1, -1, -1, -1}};

// ---- The parts --------------------------------------------------------------------------------------------------
static int unitEntityFirstPart(int unit) {
    if (unit < 0 || unit >= UNIT_TABLE_MAX) return -1;
    int monster = (short)G16(RVA_UNIT_MONSTER + (size_t)unit * UNIT_SIZE), part = monsterAbility(monster, MONSTER_ABILITY_TRIPLE_ENTITY);
    return part >= 1 && part <= 3 ? monster - part + 1 : -1;
}

static int unitsShareSquare(int a, int b) {
    size_t at = (size_t)a * UNIT_SIZE, to = (size_t)b * UNIT_SIZE;
    return G32(RVA_UNIT_X + at) == G32(RVA_UNIT_X + to) && G32(RVA_UNIT_X + 4 + at) == G32(RVA_UNIT_X + 4 + to);
}

static int unitStandsAway(int unit, int caster) {
    size_t at = (size_t)unit * UNIT_SIZE;
    if (unitsShareSquare(unit, caster)) return 0;
    return caster != unification.cast.caster || G32(RVA_UNIT_X + at) != unification.cast.x || G32(RVA_UNIT_X + 4 + at) != unification.cast.y;
}

static int unitEntityPart(int unit, int first, int caster) {
    size_t at = (size_t)unit * UNIT_SIZE;
    int part = (short)G16(RVA_UNIT_MONSTER + at) - first;
    if ((short)G16(RVA_UNIT_HP + at) <= 0 || part < 0 || part > 2) return -1;
    if (monsterAbility(first + part, MONSTER_ABILITY_TRIPLE_ENTITY) != part + 1) return -1;
    if (monsterAbility(first + part, MONSTER_ABILITY_UNIQUE) > 0) return part;
    return G16(RVA_UNIT_PLAYER + at) == G16(RVA_UNIT_PLAYER + (size_t)caster * UNIT_SIZE) ? part : -1;
}

static int findEntityUnitAway(int caster, int first, int parts, int nth) {
    int count = 0;
    for (int unit = 0, last = G32(RVA_UNIT_COUNT); unit <= last && unit < UNIT_TABLE_MAX; unit++) {
        int part = unitEntityPart(unit, first, caster);
        if (part < 0 || !(parts >> part & 1) || !unitStandsAway(unit, caster)) continue;
        if (count++ == nth) return unit;
    }
    return nth < 0 ? count : -1;
}

static int findEntityPartsMissing(int caster, int first) {
    int missing = 7;
    for (int unit = 0, last = G32(RVA_UNIT_COUNT); unit <= last && unit < UNIT_TABLE_MAX; unit++) {
        int part = unitEntityPart(unit, first, caster);
        if (part >= 0 && unitsShareSquare(unit, caster)) missing &= ~(1 << part);
    }
    return missing;
}

static int pickEntityUnitAway(int caster) {
    int first = unitEntityFirstPart(caster);
    if (first < 0) return -1;
    int parts = findEntityPartsMissing(caster, first), count = parts ? findEntityUnitAway(caster, first, parts, -1) : 0;
    if (!count) parts = 7, count = findEntityUnitAway(caster, first, parts, -1);
    return count ? findEntityUnitAway(caster, first, parts, unification.random(count)) : -1;
}

// ---- The cast ---------------------------------------------------------------------------------------------------
static long long (*nextUnificationExecute)(int, int, int, int, int, int);
static long long unificationExecuteRitual(int unit, int ritual, int x, int y, int percent, int pay) {
    __typeof__(unification.cast) outer = unification.cast;
    size_t at = (size_t)(unit < 0 ? 0 : unit) * UNIT_SIZE;
    unification.cast = (__typeof__(outer)){unit, -1, G32(RVA_UNIT_X + at), G32(RVA_UNIT_X + 4 + at)};
    long long result = nextUnificationExecute(unit, ritual, x, y, percent, pay);
    unification.cast = outer;
    return result;
}

static void showNoOneAnswered(void) {
    GAME_FN(void (*)(int, int), RVA_PLAY_SAMPLE)(0x39, 0);
    GAME_FN(void (*)(int, int), RVA_PLAY_SAMPLE)(0x0b, 0);
    GAME_FN(unsigned long long (*)(int, const char *, ...), RVA_PROGRESS_TEXT)(3000, "No one answered the summoning");
}

static int findUnificationUnit(void) {
    int caster = unification.cast.caster, unit = caster < 0 ? -1 : pickEntityUnitAway(caster);
    if (unit < 0) {
        if (unification.cast.gathered >= 0 || unitEntityFirstPart(caster) < 0) return unification.cast.gathered;
        if (ritualLinesShown()) unification.tellNone();
        return unification.cast.gathered = caster;
    }
    unification.cast.gathered = unit;
    size_t at = (size_t)unit * UNIT_SIZE;
    writeLog("unification_gathers", "caster=%d player=%d unit=%d monster=%d owner=%d x=%d y=%d", caster,
             (short)G16(RVA_UNIT_PLAYER + (size_t)caster * UNIT_SIZE), unit, (short)G16(RVA_UNIT_MONSTER + at),
             (short)G16(RVA_UNIT_PLAYER + at), G32(RVA_UNIT_X + at), G32(RVA_UNIT_X + 4 + at));
    return unit;
}

#ifndef __APPLE__
static int unificationFindHook(int owner, int plane, int x, int y, int ability, int lo, int hi) {
    if (ability == MONSTER_ABILITY_TRIPLE_ENTITY) return findUnificationUnit();
    return unification.find(owner, plane, x, y, ability, lo, hi);
}
#else
static int unificationFindHook(int owner, int plane, int x, int y, int ability, int lo, int hi, int pick) {
    if (ability == MONSTER_ABILITY_TRIPLE_ENTITY) return findUnificationUnit();
    return unification.find(owner, plane, x, y, ability, lo, hi, pick);
}
#endif

static int unificationTakeHook(int caster, int unit, int chance) {
    int named = unit >= 0 && unit == unification.cast.gathered;
    if (named && unitsShareSquare(unit, caster)) return 1;
    int result = unification.take(caster, unit, chance);
    return !result && named ? 1 : result;
}

static int unificationFindsNothing(int commander, int ritual) {
    if (unification.state <= 0 || ritual < 0 || ritual >= ritualSlotCount()) return 0;
    if (ritualEffectValueAt(ritual, RITUAL_FX_TARGET_1039, 0) != MONSTER_ABILITY_TRIPLE_ENTITY) return 0;
    if (commander < 0 || commander > G32(RVA_LAST_COMMANDER) || commander >= COMMANDER_TABLE_MAX) return 0;
    int unit = G32(RVA_COMMANDERS + (size_t)commander * COMMANDER_SIZE), first = unitEntityFirstPart(unit);
    return first < 0 || !findEntityUnitAway(unit, first, 7, -1);
}

// ---- The word ---------------------------------------------------------------------------------------------------
static int gameUnificationRandom(int n) { return GAME_FN(int (*)(int), RVA_RANDOM)(n); }

static int installUnification(void) {
    if (unification.state) return unification.state > 0;
    static const struct {
        unsigned int callRva, targetRva;
        void *hook;
        const char *name;
    } CALLS[] = {
#ifndef __APPLE__
        {RVA_RITUAL_UNIFY_FIND_CALL, RVA_UNIT_WITH_ABILITY_RANDOM, (void *)unificationFindHook, "unification_find"},
#else
        {RVA_RITUAL_UNIFY_FIND_CALL, RVA_UNIT_WITH_ABILITY_AT, (void *)unificationFindHook, "unification_find"},
#endif
        {RVA_RITUAL_UNIFY_TAKE_CALL, RVA_RITUAL_TAKE_UNIT, (void *)unificationTakeHook, "unification_take"},
    };
    unification.random = gameUnificationRandom;
    unification.tellNone = showNoOneAnswered;
    unification.find = GAME_FN(FindUnitFn, CALLS[0].targetRva);
    unification.take = GAME_FN(TakeUnitFn, RVA_RITUAL_TAKE_UNIT);
    int calls = 0;
#ifndef __APPLE__
    unsigned char *stubs = allocNear(gameBase + RVA_RITUAL_UNIFY_FIND_CALL);
    if (stubs) {
        makePagesReadExecute(stubs, 0x1000);
        for (int i = 0; i < 2; i++)
            calls += redirectCall(CALLS[i].callRva, CALLS[i].targetRva, stubs + 0x20 * i, CALLS[i].hook, CALLS[i].name, NULL);
    } else writeLog("hook_skipped", "site=unification reason=no_near_page");
#else
    for (int i = 0; i < 2; i++) {
        unsigned char *call = gameBase + CALLS[i].callRva;
        unsigned char *trampoline = blTarget(call) == gameBase + CALLS[i].targetRva ? newTrampoline(CALLS[i].hook) : NULL;
        uint32_t word = trampoline ? blTo(call, trampoline) : 0;
        if (trampoline && writeGameCode(call, &word, 4)) calls++;
        else writeLog("hook_skipped", "site=%s reason=%s", CALLS[i].name, trampoline ? "code_unwritable" : "not_the_expected_call_or_no_padding");
    }
#endif
    int sites = calls == 2 && wrapSite(SITE_EXECUTE_RITUAL, (void *)unificationExecuteRitual, (void **)&nextUnificationExecute);
    unification.state = calls + sites == 3 ? 1 : -1;
    writeInstallLogFields("unification_installed", calls + sites, 3, "calls=%d sites=%d", calls, sites);
    return unification.state > 0;
}

static void unificationLine(const char *args, int mod, int level) {
    if (level != 2) return;
    const char *p = args;
    skipSpaces(&p);
    int record = G32(RVA_RITUAL_CURRENT), line = G32(RVA_MOD_LINE);
    const char *reason = !isLineEnd(p) ? "bad_value" : record < 0 || record >= ritualSlotCount() ? "no_ritual" : NULL;
    if (!reason && !installUnification()) reason = "not_installed";
    if (reason) {
        refuseC5mLine(UNIFICATION_WORD, spellModName(mod), reason, "line=%d text=%.40s", line, args);
        return;
    }
    unsigned char *ritual = ritualWordRecord(record);
    long long *gather = NULL, *needs = NULL;
    int used = 0;
    for (; used < RITUAL_FX_MAX && ritualWordEffect(ritual, used)[0]; used++) {
        long long *fx = ritualWordEffect(ritual, used);
        if (fx[0] == RITUAL_FX_TARGET_1039 && !gather) gather = fx;
        if (fx[0] == RITUAL_FX_FXREQ && !needs) needs = fx;
    }
    if (used + !gather + !needs > RITUAL_FX_MAX) {
        refuseC5mLine(UNIFICATION_WORD, spellModName(mod), "too_many_effects", "line=%d ritual=%.48s max=%d", line, (const char *)ritual, RITUAL_FX_MAX);
        return;
    }
    if (needs && needs[1] == MONSTER_ABILITY_UNIFICATION) needs[1] = MONSTER_ABILITY_TRIPLE_ENTITY;
    if (gather) gather[1] = MONSTER_ABILITY_TRIPLE_ENTITY;
    if (!needs) addRitualWordEffect(record, RITUAL_FX_FXREQ, MONSTER_ABILITY_TRIPLE_ENTITY);
    if (!gather) addRitualWordEffect(record, RITUAL_FX_TARGET_1039, MONSTER_ABILITY_TRIPLE_ENTITY);
}

static void unificationInit(void) {
    int word = apiAddModCommand("tripleentityrejoin", unificationLine);
    writeResultLog(word, "unification_ready", "word=%d", word);
}
