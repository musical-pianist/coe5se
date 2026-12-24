#pragma once

#define SPELLWEAPON_WORD "spellweapon"
#define SPELLWEAPONITEM_WORD "spellweaponitem"

// ---- Transforms (taught_paths.h, "Transforms") --------------------------------------------------
static long long (*nextTaughtPromote)(int owner, int unit, int monster, int n);
static long long taughtPromoteHook(int owner, int unit, int monster, int n) {
    struct PathSpellsKept outer = pathSpellsKept;
    keepPathSpells(unit, monster);
    int start = beginTaughtPathTransform(unit);
    long long result = nextTaughtPromote(owner, unit, monster, n);
    endTaughtPathTransform(start);
    if (returnPathSpells(unit)) choosePathMemorized(unit);
    pathSpellsKept = outer;
    return result;
}

static long long (*nextTaughtMastery)(int unit);
static long long taughtMasteryHook(int unit) {
    int start = beginTaughtPathTransform(unit);
    long long result = nextTaughtMastery(unit);
    endTaughtPathTransform(start);
    return result;
}

typedef void (*OrderPriestFn)(int ceremony, int commander, int target);
static OrderPriestFn gameOrderPriest;
static void orderPriestHook(int ceremony, int commander, int target) {
    int start = beginTaughtPathTransform(ANY_UNIT);
    gameOrderPriest(ceremony, commander, target);
    endTaughtPathTransform(start);
}

static int (*gameFindUpgradeUnit)(int player, int x, int y, const char *limiter);
static int findUpgradeUnitHook(int player, int x, int y, const char *limiter) {
    forgetUpgradedUnit();
    int unit = gameFindUpgradeUnit(player, x, y, limiter);
    if (taughtUnitInRange(unit) && (keepPathMonsterCount || unitHasTaughtPaths(unit))) upgradedUnit = unit, upgradedFrom = taughtUnitMonster(unit);
    return unit;
}

// ---- Deaths whose unit goes on as another -------------------------------------------------------
static void (*nextTaughtKill)(int unit, int monster, int attacker);
static void taughtKillHook(int unit, int monster, int attacker) {
    if (unit >= 0 && monster >= 0 && attacker >= 0) endTaughtPathsAtDeath(unit, "kill_transform");
    nextTaughtKill(unit, monster, attacker);
}

static u64 (*nextTaughtDamageUnit)(u64, u64);
static u64 taughtDamageUnitHook(u64 unit, u64 damage) {
    if (!unitTaughtPathCount((int)unit) && !unitWearsPath((int)unit) && !(formsWatched && taughtUnitInRange((int)unit))) return nextTaughtDamageUnit(unit, damage);
    int start = transformWatchCount, before = taughtUnitMonster((int)unit);
    addTransformWatch((int)unit, 1);
    u64 result = nextTaughtDamageUnit(unit, damage);
    for (int i = start; i < transformWatchCount; i++) checkTaughtPathTransform(transformWatches[i].unit);
    transformWatchCount = start;
    if (unitBecameLegionOfGods((int)unit, before)) noteWornStartItems((int)unit);
    return result;
}

// ---- Rituals that transform or copy a unit themselves -------------------------------------------
static int ritualHasEffect(int ritual, long long id) {
    if (ritual < 0 || ritual >= ritualSlotCount()) return 0;
    unsigned char *record = ritualWordRecord(ritual);
    for (int s = 0; s < RITUAL_FX_MAX && ritualWordEffect(record, s)[0]; s++)
        if (ritualWordEffect(record, s)[0] == id) return 1;
    return 0;
}

static long long (*nextTaughtExecute)(int, int, int, int, int, int);
static long long taughtExecuteRitual(int unit, int ritual, int x, int y, int percent, int pay) {
    int transforms = ritualHasEffect(ritual, RITUAL_FX_LEVELUPMON) || ritualHasEffect(ritual, RITUAL_FX_TRANSFORMTARG);
    int start = transforms ? beginTaughtPathTransform(ANY_UNIT) : 0, outer = simulacrumCaster;
    forgetUpgradedUnit();
    settleSimulacrumUnit();
    simulacrumCaster = ritualHasEffect(ritual, RITUAL_FX_SIMULACRUM) ? unit : -1;
    long long result = nextTaughtExecute(unit, ritual, x, y, percent, pay);
    settleSimulacrumUnit();
    simulacrumCaster = outer;
    if (transforms) endTaughtPathTransform(start);
    return result;
}

// ---- Installing ---------------------------------------------------------------------------------
#define TAUGHT_PATH_SITES 6
static int installTaughtPathSites(void) {
    return wrapSite(SITE_PROMOTE_UNIT, (void *)taughtPromoteHook, (void **)&nextTaughtPromote) +
           wrapSite(SITE_MASTERY_TRANSFORM, (void *)taughtMasteryHook, (void **)&nextTaughtMastery) +
           wrapSite(SITE_BATTLE_TRANSFORM, (void *)taughtKillHook, (void **)&nextTaughtKill) +
           wrapSite(SITE_DAMAGE_UNIT, (void *)taughtDamageUnitHook, (void **)&nextTaughtDamageUnit) +
           wrapSite(SITE_EXECUTE_RITUAL, (void *)taughtExecuteRitual, (void **)&nextTaughtExecute) +
           apiObserve(SITE_AFTER_GAME_TURN, NULL, learnPathsEachMonth);
}

#define TAUGHT_PATH_PARTS (15 + TAUGHT_PATH_SITES)

// @platform-split taught_path_readers: Windows hooks RVA_UNIT_FIRST_SPELL_PATH's entry and redirects RVA_UNIT_HAS_SPELL_ATTACK's two calls, for its entry can't be moved; Mac points both functions' callers at the hooks (macHookCalls)
static int installTaughtPaths(void) {
    if (taughtPathsState) return taughtPathsState > 0;
    if (!featureOn(FEATURE_TAUGHT_PATHS)) return 0;
    taughtPathsState = -1;
    if (!ensureTaughtPathStore()) return 0;
    int unitLife = installUnitLifeHooks() + installItemSlotNet() + installItemSlotReplay() + installItemSlotWeapons();
    int readers = installUnitLevelHooks();
    struct { unsigned int rva; void *hook; void **game; } hooks[] = {
        {RVA_UNIT_STRENGTH_CORE, (void *)unitStrengthCoreHook, (void **)&gameUnitStrengthCore},
        {RVA_ORDER_PRIEST, (void *)orderPriestHook, (void **)&gameOrderPriest},
        {RVA_FIND_UPGRADE_UNIT, (void *)findUpgradeUnitHook, (void **)&gameFindUpgradeUnit},
        {RVA_LEARN_START_SPELLS, (void *)taughtStartSpellsHook, (void **)&gameLearnStartSpells},
#ifndef __APPLE__
        {RVA_UNIT_FIRST_SPELL_PATH, (void *)unitFirstSpellPathHook, (void **)&gameUnitFirstSpellPath},
#endif
    };
    for (size_t i = 0; i < sizeof hooks / sizeof hooks[0]; i++) {
        void *target = gameBase + hooks[i].rva;
        readers += fanpatchHookCreate(target, hooks[i].hook, hooks[i].game) && fanpatchHookEnable(target, 1);
    }
#ifdef __APPLE__
    gameUnitFirstSpellPath = GAME_FN(UnitFn, RVA_UNIT_FIRST_SPELL_PATH);
    readers += macHookCalls(RVA_UNIT_FIRST_SPELL_PATH, (void *)unitFirstSpellPathHook, "unit_first_spell_path") > 0;
    itemSpellFirstPath = unitFirstSpellPathHook;
    int attacks = macHookCalls(RVA_UNIT_HAS_SPELL_ATTACK, (void *)unitHasSpellAttackHook, "unit_has_spell_attack");
#else
    int attacks = redirectBattleCall(RVA_UNIT_HAS_SPELL_ATTACK_CALL, RVA_UNIT_HAS_SPELL_ATTACK, (void *)unitHasSpellAttackHook, "unit_has_spell_attack") +
                  redirectBattleCall(RVA_UNIT_HAS_SPELL_ATTACK_CALL_2, RVA_UNIT_HAS_SPELL_ATTACK, (void *)unitHasSpellAttackHook, "unit_has_spell_attack_2");
#endif
    int sites = installTaughtPathSites();
    readers += redirectBattleCall(RVA_MAP_ITEM_RATING_CALL, RVA_AI_ITEM_USE_RATING, (void *)mapItemRatingHook, "map_item_rating") +
               redirectBattleCall(RVA_UNIT_CARD_ITEM_CLICK_CALL, RVA_ITEM_TRANSFER, (void *)cardItemTransferHook, "unit_card_item_give");
    readers += installEnforceItemsHook();
    int ok = unitLife + readers + attacks + sites;
    taughtPathsState = ok == TAUGHT_PATH_PARTS ? 1 : -1;
    writeInstallLogFields("taught_paths_installed", ok, TAUGHT_PATH_PARTS, "unit_life=%d readers=%d attack_calls=%d sites=%d", unitLife, readers, attacks, sites);
    return taughtPathsState > 0;
}

// ---- Monsters: keepspellpaths -------------------------------------------------------------------
static void keepspellpathsLine(const char *args, int mod, int level) {
    if (level != 2) return;
    const char *p = args, *reason = NULL;
    long long on = 1;
    int monster = G32(RVA_MONSTER_CURRENT);
    skipSpaces(&p);
    if (!isLineEnd(p) && (!readSpellNumber(&p, &on) || (skipSpaces(&p), !isLineEnd(p)) || on < 0 || on > 1)) reason = "bad_value";
    else if (!monsterRecord(monster)) reason = "no_monster";
    else if (on && (!installCustomAfflictions() || !installTaughtPaths())) reason = "hooks_failed";
    else if (!setMonsterKeepsPaths(monster, (int)on)) reason = "out_of_memory";
    if (reason) refuseC5mLine("keepspellpaths", spellModName(mod), reason, "line=%d text=%.40s", G32(RVA_MOD_LINE), args);
}

static void taughtPathsInit(void) {
    int word = apiAddModCommand("keepspellpaths", keepspellpathsLine);
    writeLog("taught_paths_ready", "paths_max=%d keepspellpaths=%d", UNIT_PATHS_MAX, word);
}

// ---- The line's arguments -----------------------------------------------------------------------
static int readTaughtPathArgs(const char *word, const char *args, const char *mod, int *key, int *level) {
    const char *p = args, *reason = NULL;
    char name[SPELL_PATH_NAME_MAX + 2] = "";
    long long path = -1, wanted = 0;
    skipSpaces(&p);
    if (*p == '"') {
        int length = readSpellQuoted(&p, name, sizeof name);
        path = length > 0 && length <= SPELL_PATH_NAME_MAX ? spellPathMadeAs(name, 1) : -1;
        if (path < 0) reason = "unknown_path";
    } else if (!readSpellNumber(&p, &path) || path < 1 || path >= spellPathCount()) reason = "bad_path";
    if (!reason && (!readSpellNumber(&p, &wanted) || wanted < 0)) reason = "bad_value";
    skipSpaces(&p);
    if (!reason && !isLineEnd(p)) reason = "bad_value";
    if (!reason && (*key = taughtPathKeyOf((int)path)) < 0) reason = "too_many_paths";
    if (reason) {
        refuseC5mLine(word, mod, reason, "line=%d text=%.60s cause=%s", G32(RVA_MOD_LINE), args, strcmp(reason, "too_many_paths") ? "-" : CAUSE_ALL_MODS);
        return 0;
    }
    *level = wanted > TAUGHT_LEVEL_MAX ? TAUGHT_LEVEL_MAX : (int)wanted;
    return 1;
}

// ---- Rituals ------------------------------------------------------------------------------------
static const char *taughtPathRitualLine(const char *line, size_t len, int mod, int level) {
    if (level != 2 || !spellWordIs(line, len, SPELLWEAPON_WORD) || G32(RVA_MONSTER_CURRENT) >= 0 || G32(RVA_ITEM_CURRENT) >= 0) return line;
    int ritual = G32(RVA_RITUAL_CURRENT);
    if (ritual < 0 || ritual >= ritualSlotCount()) return line;
    int key, wanted;
    if (!readTaughtPathArgs(SPELLWEAPON_WORD, line + len, spellModName(mod), &key, &wanted)) return NULL;
    if (!installCustomAfflictions() || !installTaughtPaths()) {
        refuseC5mLine(SPELLWEAPON_WORD, spellModName(mod), "hooks_failed", "line=%d", G32(RVA_MOD_LINE));
        return NULL;
    }
    return addRitualStandIn(SPELLWEAPON_WORD, RITUAL_LINE_TEACH, key, wanted, mod);
}

static void teachRitualTarget(int unit, int key, int level, int ritual) {
    const char *reason = changeUnitPath(unit, key, level, "ritual");
    if (reason) refuseTaughtPath(reason, "ritual", (const char *)ritualWordRecord(ritual), unit, key, level);
}

// ---- Items (taught_path_items.h) ----------------------------------------------------------------
static int taughtPathItemLine(const char *line, size_t len, int mod, int level) {
    int worn = spellWordIs(line, len, SPELLWEAPONITEM_WORD);
    const char *word = worn ? SPELLWEAPONITEM_WORD : SPELLWEAPON_WORD;
    if (level != 2 || !spellWordIs(line, len, word) || G32(RVA_MONSTER_CURRENT) >= 0) return 0;
    int item = G32(RVA_ITEM_CURRENT), key, wanted;
    if (item < 0 || item >= tableRecords(TABLE_ITEM)) return 0;
    if (!readTaughtPathArgs(word, line + len, spellModName(mod), &key, &wanted)) return 1;
    const char *reason = installCustomAfflictions() && installItemSlotHooks() && installTaughtPaths() ? addItemTaughtPath(item, key, wanted, worn) : "hooks_failed";
    if (reason) refuseC5mLine(word, spellModName(mod), reason, "line=%d item=%d text=%.60s", G32(RVA_MOD_LINE), item, line + len);
    else writeLog("item_word_added", "word=%s value=%d path=%d worn=%d item=%d mod=%d", word, wanted, taughtPathKeys[key].number, worn, item, mod);
    return 1;
}

// ---- Events -------------------------------------------------------------------------------------
static int taughtPathEventLine(const char *line, int level, const char *mod) {
    size_t len = strcspn(line, " \t");
    if (!spellWordIs(line, len, SPELLWEAPON_WORD)) return 0;
    if (G32(RVA_EVENT_STATE) < 1) return 0;
    if (level == 2) installTaughtPaths();
    if (level != 3) return 0;
    int key, wanted;
    if (!readTaughtPathArgs(SPELLWEAPON_WORD, line + len, mod, &key, &wanted)) return 1;
    int tx = G32(RVA_EVENT_TARGET_X), ty = G32(RVA_EVENT_TARGET_Y), target = tx >= 0 && ty >= 0 ? tx * MAP_COLUMN_SQUARES + ty : -1;
    int player = G32(RVA_EVENT_STATE) == PLAYER_EVENT;
    const unsigned char *marks = gameBase + RVA_SQUARE_EVENT_A;
    for (size_t i = 0; i < (player ? 1 : SQUARE_EVENT_A_SIZE); i++) {
        if (player ? target < 0 : !marks[i]) continue;
        int unit = eventTargetUnit(target >= 0 ? target : (int)i);
        const char *reason = unit < 0 ? NULL : installTaughtPaths() ? changeUnitPath(unit, key, wanted, "event") : "hooks_failed";
        if (reason) refuseTaughtPath(reason, "event", EVENT_SOURCE, unit, key, wanted);
    }
    return 1;
}
