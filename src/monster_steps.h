#pragma once

#define STEP_SPAWN_FIRST 0xb5
#define STEP_SPAWN_LAST  0xba

static struct {
    int (*abilityTotal)(int unit, int ability, int add, char *out, int outIf, int *last);
    int (*maxHp)(int unit);
    int (*isSea)(int x, int y);
    int (*planeAt)(int x, int y);
} stepGame;

typedef struct { int monster, ability; } MonsterStepSeen;
typedef struct { int monster, ability, line, mod; } MonsterStepLine;
static struct {
    MonsterStepSeen *seen;
    int seenCount, seenCapacity;
    MonsterStepLine *lines;
    int lineCount, lineCapacity;
    int *codes;
    int codeCount, codeCapacity;
} steps;

static const struct { const char *word; int ability; } MONSTER_STEP_WORDS[] = {
    {"growtime", GROWTH_TIME_ABILITY}, {"growoffs", MONSTER_ABILITY_GROWOFFS}, {"spawnoffs", MONSTER_ABILITY_SPAWNOFFS},
    {"spawnmon", STEP_SPAWN_FIRST}, {"spawnmonaway", STEP_SPAWN_FIRST + 2}, {"spawn1d6mon", STEP_SPAWN_FIRST + 4},
    {"spawn2d6mon", STEP_SPAWN_FIRST + 5}, {"growhp", MONSTER_ABILITY_GROWHP}, {"shrinkhp", MONSTER_ABILITY_SHRINKHP},
    {"firstshape", MONSTER_ABILITY_FIRSTSHAPE}, {"secondshape", MONSTER_ABILITY_SECONDSHAPE}, {"split", MONSTER_ABILITY_SPLIT},
    {"mastery", MONSTER_ABILITY_MASTERY}, {"lookslike", MONSTER_ABILITY_LOOKSLIKE}, {"landshape", MONSTER_ABILITY_LANDSHAPE},
    {"watershape", MONSTER_ABILITY_LANDSHAPE + 1}, {"elysiumshape", MONSTER_ABILITY_ELYSIUMSHAPE}, {"celestialshape", MONSTER_ABILITY_ELYSIUMSHAPE + 1},
    {"skyshape", MONSTER_ABILITY_ELYSIUMSHAPE + 2}, {"agarthashape", MONSTER_ABILITY_ELYSIUMSHAPE + 3}, {"infernoshape", MONSTER_ABILITY_ELYSIUMSHAPE + 4},
    {"hadesshape", MONSTER_ABILITY_ELYSIUMSHAPE + 5}, {"aztlanshape", MONSTER_ABILITY_ELYSIUMSHAPE + 6}, {"primalshape", MONSTER_ABILITY_ELYSIUMSHAPE + 7},
    {"elementalshape", MONSTER_ABILITY_ELYSIUMSHAPE + 8}, {"voidshape", MONSTER_ABILITY_ELYSIUMSHAPE + 9},
};

static const char *const TERRAIN_CODE_WORDS[] = {
    "recterr", "classcitterr", "hometerr", "likesterr", "lovesterr", "hatesterr", "growterr", "reformloc", "healonterr", "dmgonterr",
    "terrstealth", "colonyterr", "bringerofplenty", "terr", "nearby1req", "nearby3req", "nearby5req", "nearby7req", "nearby99req", "nonearby1req",
    "nonearby3req", "nonearby5req", "nonearby7req", "nonearby99req", "rebateterr20", "rebateterr50", "enchreqterr", "chooseterrloc", "randterrloc",
};

static long long monsterStepLength(int ability, long long value) {
    return !value && (ability == MONSTER_ABILITY_GROWOFFS || ability == MONSTER_ABILITY_SPAWNOFFS) ? 1 : value;
}

static int monsterStepLands(int monster, int ability, long long value) {
    lua_Integer min, max;
    long long step = monsterStepLength(ability, value);
    monsterOffsetRange(ability, monster, &min, &max);
    return !step || (step >= min && step <= max);
}

static int unitStepLands(int unit, int ability, long long value) {
    int monster = (short)unitMonsterNumber(unit);
    if (monster < 0 || monsterStepLands(monster, ability, value)) return 1;
    for (int i = 0; i < steps.seenCount; i++)
        if (steps.seen[i].monster == monster && steps.seen[i].ability == ability) return 0;
    if (growList((void **)&steps.seen, &steps.seenCapacity, steps.seenCount + 1, sizeof *steps.seen))
        steps.seen[steps.seenCount++] = (MonsterStepSeen){monster, ability};
    lua_Integer min, max;
    monsterOffsetRange(ability, monster, &min, &max);
    const char *mod = monsterMadeByName(monster), *word = ritualEffectWord(ability);
    writeLogWarning("monster_step_refused", "reason=out_of_range mod=%.63s unit=%d monster=%d name=%.47s word=%.31s value=%lld min=%lld max=%lld",
                    mod ? mod : "", unit, monster, (const char *)monsterRecord(monster), word ? word : "", monsterStepLength(ability, value),
                    (long long)min, (long long)max);
    return 0;
}

// ---- The ground's shapes --------------------------------------------------------------------------
static int walkGroundShapes(int unit, int apply) {
    size_t at = (size_t)unit * UNIT_SIZE;
    short was = (short)G16(RVA_UNIT_MONSTER + at);
    int x = G32(RVA_UNIT_X + at), y = G32(RVA_UNIT_X + 4 + at), sea = stepGame.isSea(x, y), plane = stepGame.planeAt(x, y), lands = 1;
    int abilities[] = {MONSTER_ABILITY_SECONDSHAPE, MONSTER_ABILITY_LANDSHAPE + (sea != 0), plane < 0 ? 0 : MONSTER_ABILITY_ELYSIUMSHAPE + plane};
    for (size_t i = 0; i < sizeof abilities / sizeof abilities[0]; i++) {
        if (!abilities[i]) continue;
        int monster = (short)G16(RVA_UNIT_MONSTER + at);
        int value = i == 2 && plane > PLANE_ELYSIUM2 ? modPlaneShapeOffset(monster, plane) : stepGame.abilityTotal(unit, abilities[i], 0, NULL, 0, NULL);
        if (!value || (!i && value < 0)) continue;
        if (!unitStepLands(unit, abilities[i], value)) {
            lands = 0;
            continue;
        }
        G16(RVA_UNIT_MONSTER + at) = (short)(i ? monster + value : monster - 1);
        if (!apply) continue;
        int hp = (short)G16(RVA_UNIT_HP + at), most = stepGame.maxHp(unit);
        if (most < hp) hp = most;
        G16(RVA_UNIT_HP + at) = (short)(i && hp < 1 ? 1 : hp);
    }
    if (!apply) G16(RVA_UNIT_MONSTER + at) = was;
    return lands;
}

static void (*gameUnitFitTerrain)(int unit);
static void unitFitTerrainHook(int unit) {
    if (unit >= 0 && unit < UNIT_TABLE_MAX && (short)G16(RVA_UNIT_HP + (size_t)unit * UNIT_SIZE) > 0 && unitMonsterNumber(unit) >= 0 &&
        !walkGroundShapes(unit, 0)) {
        walkGroundShapes(unit, 1);
        return;
    }
    gameUnitFitTerrain(unit);
}

// ---- lookslike --------------------------------------------------------------------------------------
static int (*gameUnitCountsAs)(int unit, int player);
static int unitCountsAsHook(int unit, int player) {
    int as = gameUnitCountsAs(unit, player);
    if (as >= -1 && as <= G32(RVA_MONSTER_COUNT)) return as;
    unitStepLands(unit, MONSTER_ABILITY_LOOKSLIKE, (long long)as - (short)unitMonsterNumber(unit));
    return -1;
}

static void countsAsFatalHook(int failed, const char *text, ...) { (void)failed, (void)text; }

// ---- Spawning and splitting ---------------------------------------------------------------------------
static int spawnCountHook(int unit, int ability, int add, char *out, int outIf, int *last) {
    int count = stepGame.abilityTotal(unit, ability, add, out, outIf, last);
    if (count <= 0) return count;
    return unitStepLands(unit, MONSTER_ABILITY_SPAWNOFFS, stepGame.abilityTotal(unit, MONSTER_ABILITY_SPAWNOFFS, 0, NULL, 0, NULL)) ? count : 0;
}

static int splitValueHook(int unit, int ability, int add, char *out, int outIf, int *last) {
    int value = stepGame.abilityTotal(unit, ability, add, out, outIf, last);
    return value > 0 && !unitStepLands(unit, ability, value) ? 0 : value;
}

// ---- Soul contracts --------------------------------------------------------------------------------------
#define SOUL_CONTRACT_MASTER 0x506
#define SOUL_CONTRACT_FORM   0x507
static int (*soulFindMonster)(const char *name, int random);

static int isSoulContractHeld(int unit) {
    if (unit < 0 || !soulFindMonster) return 0;
    for (int i = 0; i < UNIT_TEMP_ABILITIES; i++) {
        size_t id = RVA_UNIT_TEMP_ABILITY_IDS + (size_t)unit * UNIT_SIZE + (size_t)i * 2, value = RVA_UNIT_TEMP_ABILITY_VALUES + (size_t)unit * UNIT_SIZE + (size_t)i * 4;
        if (!G16(id)) return 0;
        if ((short)G16(id) != SOUL_CONTRACT_MASTER) continue;
        int master = G32(value);
        if (master >= -1 && master <= G32(RVA_MONSTER_COUNT)) return 0;
        writeLogWarning("soul_contract_refused", "reason=out_of_range unit=%d ability=%d value=%d max=%d", unit, SOUL_CONTRACT_MASTER, master, G32(RVA_MONSTER_COUNT));
        G16(id) = -1;
        G32(value) = 0;
        return 1;
    }
    return 0;
}

static void holdReformMonster(int unit, int *monster) {
    if (!soulFindMonster || *monster <= G32(RVA_MONSTER_COUNT)) return;
    writeLogWarning("soul_contract_refused", "reason=out_of_range unit=%d ability=%d value=%d max=%d", unit, SOUL_CONTRACT_FORM, *monster, G32(RVA_MONSTER_COUNT));
    *monster = soulFindMonster("Devil", 0);
}

// ---- Terrain codes --------------------------------------------------------------------------------------
static int (*gameTerrainMatch)(int code, int x, int y);
static int terrainMatchHook(int code, int x, int y) {
    if (isTerrainMatchCode(code)) return gameTerrainMatch(code, x, y);
    if (isTerrainRule(code)) return matchTerrainRule(code, x, y);
    for (int i = 0; i < steps.codeCount; i++)
        if (steps.codes[i] == code) return 0;
    if (growList((void **)&steps.codes, &steps.codeCapacity, steps.codeCount + 1, sizeof *steps.codes)) steps.codes[steps.codeCount++] = code;
    writeLogWarning("terrain_code_refused", "reason=bad_terrain code=%d x=%d y=%d min=%d max=%d", code, x, y, TERRAIN_MATCH_CODE_MIN, TERRAIN_TABLE_MAX - 1);
    return 0;
}

// ---- The .c5m lines -------------------------------------------------------------------------------------
static void monsterStepsBeforePass(int level) {
    if (level == 2) steps.lineCount = steps.seenCount = steps.codeCount = 0;
}

static void monsterStepLine(const char *line, size_t len, int mod, int level) {
    if (level != 2) return;
    int monster = G32(RVA_MONSTER_CURRENT);
    for (size_t i = 0; monster >= 0 && i < sizeof MONSTER_STEP_WORDS / sizeof MONSTER_STEP_WORDS[0]; i++) {
        if (*line != *MONSTER_STEP_WORDS[i].word || !spellWordIs(line, len, MONSTER_STEP_WORDS[i].word)) continue;
        if (growList((void **)&steps.lines, &steps.lineCapacity, steps.lineCount + 1, sizeof *steps.lines))
            steps.lines[steps.lineCount++] = (MonsterStepLine){monster, MONSTER_STEP_WORDS[i].ability, G32(RVA_MOD_LINE), mod};
        return;
    }
    for (size_t i = 0; i < sizeof TERRAIN_CODE_WORDS / sizeof TERRAIN_CODE_WORDS[0]; i++) {
        if (*line != *TERRAIN_CODE_WORDS[i] || !spellWordIs(line, len, TERRAIN_CODE_WORDS[i])) continue;
        const char *p = line + len;
        long long code;
        if (readSpellNumber(&p, &code) && !isTerrainMatchCode(code))
            refuseC5mLine(TERRAIN_CODE_WORDS[i], spellModName(mod), "bad_terrain", "line=%d text=%.40s min=%d max=%d", G32(RVA_MOD_LINE), line + len,
                          TERRAIN_MATCH_CODE_MIN, TERRAIN_TABLE_MAX - 1);
        return;
    }
}

static int refuseMonsterStep(int monster, int ability, int partner, long long value) {
    const MonsterStepLine *from = NULL;
    for (int pass = 0; pass < 2 && !from; pass++)
        for (int i = steps.lineCount - 1; i >= 0 && !from; i--)
            if (steps.lines[i].monster == monster && steps.lines[i].ability == (pass ? partner : ability)) from = &steps.lines[i];
    const char *mod = from ? spellModName(from->mod) : monsterMadeByName(monster), *word = ritualEffectWord(from ? from->ability : ability);
    if (!mod) return 0;
    lua_Integer min, max;
    monsterOffsetRange(ability, monster, &min, &max);
    refuseC5mLine(word ? word : "", mod, "past_last_monster", "line=%d monster=%.47s value=%lld min=%lld max=%lld", from ? from->line : 0,
                  (const char *)monsterRecord(monster), monsterStepLength(ability, value), (long long)min, (long long)max);
    return 1;
}

static void monsterStepsAfterPass(int level) {
    if (level != 2) return;
    for (int m = 0; m <= G32(RVA_MONSTER_COUNT) && m < tableRecords(TABLE_MONSTER); m++) {
        if (!monsterRecord(m)) continue;
        int *pairs = (int *)(uintptr_t)(monsterRecord(m) + MONSTER_ABILITIES);
        int grows = 0, spawns = 0, growOffs = 0, spawnOffs = 0;
        for (int i = 0; i < MONSTER_ABILITY_PAIRS && pairs[2 * i]; i++) {
            int ability = pairs[2 * i], value = pairs[2 * i + 1];
            if (ability == GROWTH_TIME_ABILITY && value > 0) grows = ability;
            else if (ability == MONSTER_ABILITY_GROWOFFS) growOffs = value;
            else if (ability == MONSTER_ABILITY_SPAWNOFFS) spawnOffs = value;
            else if (ability >= STEP_SPAWN_FIRST && ability <= STEP_SPAWN_LAST && value > 0) spawns = ability;
            else if (offsetAbilityUse(ability) != OFFSET_NONE && !monsterStepLands(m, ability, value) && refuseMonsterStep(m, ability, ability, value) &&
                     offsetAbilityUse(ability) == OFFSET_RECORD)
                pairs[2 * i + 1] = 0;
        }
        if ((grows || monsterGrowsByDeeds(m)) && !growthChanceTotal(m) && !monsterStepLands(m, MONSTER_ABILITY_GROWOFFS, growOffs))
            refuseMonsterStep(m, MONSTER_ABILITY_GROWOFFS, GROWTH_TIME_ABILITY, growOffs);
        if (spawns && !monsterStepLands(m, MONSTER_ABILITY_SPAWNOFFS, spawnOffs)) refuseMonsterStep(m, MONSTER_ABILITY_SPAWNOFFS, spawns, spawnOffs);
    }
}

// ---- The hooks --------------------------------------------------------------------------------------------
static void monsterStepsInit(void) {
    stepGame.abilityTotal = GAME_FN(int (*)(int, int, int, char *, int, int *), RVA_UNIT_ABILITY_TOTAL);
    stepGame.maxHp = GAME_FN(int (*)(int), RVA_UNIT_MAX_HP);
    stepGame.isSea = GAME_FN(int (*)(int, int), RVA_SQUARE_IS_SEA);
    stepGame.planeAt = GAME_FN(int (*)(int, int), RVA_PLANE_AT);
    const struct { unsigned int rva; const char *name; } spawns[] = {
        {RVA_UPKEEP_SPAWNMON_CALL, "upkeep_spawnmon"}, {RVA_UPKEEP_SPAWN1D3_CALL, "upkeep_spawn1d3mon"}, {RVA_UPKEEP_SPAWN1D6_CALL, "upkeep_spawn1d6mon"},
        {RVA_UPKEEP_SPAWN2D6_CALL, "upkeep_spawn2d6mon"}, {RVA_UPKEEP_SPAWNAWAY_CALL, "upkeep_spawnmonaway"},
    };
    int calls = redirectBattleCall(RVA_SPLIT_ABILITY_CALL, RVA_UNIT_ABILITY_TOTAL, (void *)splitValueHook, "split_ability") +
                redirectBattleCall(RVA_COUNTS_AS_FATAL_CALL, RVA_FATAL_IF, (void *)countsAsFatalHook, "counts_as_fatal");
    for (size_t i = 0; i < sizeof spawns / sizeof spawns[0]; i++)
        calls += redirectBattleCall(spawns[i].rva, RVA_UNIT_ABILITY_TOTAL, (void *)spawnCountHook, spawns[i].name);
    const struct { unsigned int rva; void *hook, **game; } hooks[] = {
        {RVA_UNIT_FIT_TERRAIN, (void *)unitFitTerrainHook, (void **)&gameUnitFitTerrain},
        {RVA_UNIT_COUNTS_AS_MONSTER, (void *)unitCountsAsHook, (void **)&gameUnitCountsAs},
        {RVA_TERRAIN_MATCH, (void *)terrainMatchHook, (void **)&gameTerrainMatch},
    };
    int entries = 0;
    for (size_t i = 0; i < sizeof hooks / sizeof hooks[0]; i++) {
        void *target = gameBase + hooks[i].rva;
        entries += fanpatchHookCreate(target, hooks[i].hook, hooks[i].game) && fanpatchHookEnable(target, 1);
    }
    soulFindMonster = GAME_FN(int (*)(const char *, int), RVA_FIND_MONSTER);
    entries += installComputedHook(SITE_IMMORTAL_REFORM);
    writeInstallLogFields("monster_steps_installed", calls + entries, 11, "calls=%d entries=%d", calls, entries);
}
