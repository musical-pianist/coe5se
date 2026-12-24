#pragma once

#define SPLIT_WORD          "split"
#define SPLIT_DEPLOY_MODE   3
#define SPLIT_SAMPLE        0x60

#define SPLIT_MAX           16

typedef struct {
    int monster, to, line, mark;
    int copied;
    char mod[64], name[MONSTER_NAME_SIZE];
} SplitRule;

static struct {
    SplitRule *rules;
    int count, capacity;
    int unit, monster;
} split = {.unit = -1};

static struct {
    int (*abilityTotal)(int unit, int ability, int add, char *out, int outIf, int *last);
    int (*maxHp)(int unit);
    int (*newUnit)(int x, int y, int player, int commander, int monster);
    void (*deploy)(int unit, int x, int y, int mode);
    void (*announce)(int unit, int parts);
    void (*settle)(int unit, int x, int y);
} splitGame;

static SplitRule *splitRuleOf(int monster) {
    for (int i = 0; i < split.count; i++)
        if (split.rules[i].monster == monster) return &split.rules[i];
    return NULL;
}

static int splitMonstersOf(int monster, int to[SPLIT_MAX]) {
    int count = 0;
    for (int i = 0; i < split.count && count < SPLIT_MAX; i++)
        if (split.rules[i].monster == monster) to[count++] = split.rules[i].to;
    return count;
}

static void clearMonsterSplit(int monster) {
    int kept = 0;
    for (int i = 0; i < split.count; i++)
        if (split.rules[i].monster != monster) split.rules[kept++] = split.rules[i];
    split.count = kept;
}

static int addMonsterSplit(int monster, SplitRule rule) {
    if (!growList((void **)&split.rules, &split.capacity, split.count + 1, sizeof *split.rules)) return 0;
    rule.monster = monster;
    split.rules[split.count++] = rule;
    return 1;
}

static int copyMonsterSplit(int source, int target) {
    if (source == target) return 1;
    clearMonsterSplit(target);
    for (int i = 0, count = split.count; i < count; i++)
        if (split.rules[i].monster == source) {
            SplitRule copy = split.rules[i];
            copy.copied = 1;
            if (!addMonsterSplit(target, copy)) return 0;
        }
    return 1;
}

static void splitWordsBeforePass(int level) {
    if (level == 2) split.count = 0, split.unit = -1;
}

static int splitLeadsTo(int from, int target, int mark) {
    if (from == target) return 1;
    for (int i = 0; i < split.count; i++) {
        SplitRule *r = &split.rules[i];
        if (r->monster != from) continue;
        if (r->mark == mark) return 0;
        r->mark = mark;
        if (splitLeadsTo(r->to, target, mark)) return 1;
    }
    return 0;
}

static void splitWordsAfterPass(int level) {
    if (level != 2) return;
    int kept = 0, count = split.count;
    for (int i = 0; i < count; i++) {
        SplitRule r = split.rules[i];
        int others[SPLIT_MAX];
        split.count = kept;
        r.mark = -1;
        r.to = monsterByName(r.name);
        const char *problem = r.to < 0 ? "unknown_monster" : r.to == r.monster ? "same_monster"
                            : splitMonstersOf(r.monster, others) == SPLIT_MAX ? "too_many_splits"
                            : splitLeadsTo(r.to, r.monster, i) ? "split_loop" : NULL;
        if (problem) {
            const char *cause = r.copied ? "copystats" : "-";
            for (int k = 0; k < kept && (!strcmp(problem, "too_many_splits") || !strcmp(problem, "split_loop")); k++)
                if (strcmp(split.rules[k].mod, r.mod)) cause = split.rules[k].mod;
            refuseC5mLine(SPLIT_WORD, r.mod, problem, "line=%d monster=%.47s name=%.47s cause=%s", r.line, (const char *)monsterRecord(r.monster), r.name, cause);
        }
        else split.rules[kept++] = r;
    }
    split.count = kept;
}

static const char *splitLineHook(const char *line, size_t len, int mod, int level) {
    if (level != 2 || !spellWordIs(line, len, SPLIT_WORD)) return line;
    int monster = G32(RVA_MONSTER_CURRENT);
    const char *p = line + len, *text;
    skipSpaces(&p);
    text = p;
    if (*p != '"') {
        long long value;
        if (readSpellNumber(&p, &value) && !value) clearMonsterSplit(monster);
        return line;
    }
    SplitRule rule = {.monster = monster, .to = -1, .line = G32(RVA_MOD_LINE)};
    int read = readKillQuoted(&p, rule.name, sizeof rule.name);
    skipSpaces(&p);
    if (!read || !isLineEnd(p)) {
        refuseC5mLine(SPLIT_WORD, spellModName(mod), read && *p == '"' ? "use_split" : "bad_value", "line=%d text=%.60s", G32(RVA_MOD_LINE), text);
        return NULL;
    }
    if (!monsterRecord(monster)) {
        refuseC5mLine(SPLIT_WORD, spellModName(mod), "no_monster", "line=%d", G32(RVA_MOD_LINE));
        return NULL;
    }
    snprintf(rule.mod, sizeof rule.mod, "%s", spellModName(mod));
    if (!addMonsterSplit(monster, rule)) refuseC5mLine(SPLIT_WORD, spellModName(mod), "out_of_memory", "line=%d", G32(RVA_MOD_LINE));
    return NULL;
}

// ---- The death -----------------------------------------------------------------------------------
static int splitShapeAnswer(int unit, int game) {
    split.unit = -1;
    int monster = unitMonsterNumber(unit), named = split.count && unit != wholeKillUnit && splitRuleOf(monster);
    if (!named) return game > 0 && !unitStepLands(unit, MONSTER_ABILITY_FIRSTSHAPE, game) ? 0 : game;
    split.unit = unit, split.monster = monster;
    return 1;
}

static const char *splitUniqueTaken(int monster, const int *units, int count) {
    if (monsterAbility(monster, MONSTER_ABILITY_UNIQUE) <= 0 || testFieldAllowsSecondUnique()) return NULL;
    int living = uniqueGroupSearch(monster, -1);
    for (int i = 0; i < count; i++)
        if (units[i] == living) return i ? "unique_made_already" : "unique_is_the_first";
    return NULL;
}

static int makeSplitUnit(const int *units, int count, int monster, const char **why) {
    int unit = units[0];
    size_t at = (size_t)unit * UNIT_SIZE;
    int battle = *(const unsigned char *)GAME_PTR(RVA_IN_BATTLE) != 0, cellX = -1, cellY = -1;
    int x = G32(battle ? RVA_BATTLE_X : RVA_UNIT_X + at), y = G32(battle ? RVA_BATTLE_Y : RVA_UNIT_X + 4 + at);
    if (x < 0 || y < 0) return *why = "off_map", -1;
    if ((*why = splitUniqueTaken(monster, units, count))) return -1;
    if (battle) unitBattleCell(unit, &cellX, &cellY);
    int made = splitGame.newUnit(x, y, (short)G16(RVA_UNIT_PLAYER + at), -1, monster);
    if (made < 0) return *why = "no_free_slot", -1;
    if (!battle) {
        splitGame.settle(made, x, y);
        return made;
    }
    unsigned long long summoned = *(const unsigned long long *)GAME_PTR(RVA_UNITS + at) & UNIT_STATE_BATTLE_SUMMON;
    *(unsigned long long *)GAME_PTR(RVA_UNITS + (size_t)made * UNIT_SIZE) |= UNIT_STATE_REMOVE_AFTER_BATTLE | summoned;
    splitGame.deploy(made, cellX, cellY, SPLIT_DEPLOY_MODE);
    if (!summoned && summonFightsDepth > 0) {
        if (growList((void **)&stayingSummons.list, &stayingSummons.capacity, stayingSummons.count + 1, sizeof(int)))
            stayingSummons.list[stayingSummons.count++] = made;
        else writeLogWarning("split_not_kept", "unit=%d reason=out_of_memory", made);
    }
    return made;
}

static void logUnitSplit(int from, const int *units, const int *monsters, int count) {
    char unitList[SPLIT_MAX * 12] = "", monsterList[SPLIT_MAX * 12] = "";
    for (int i = 0; i < count; i++) {
        size_t u = strlen(unitList), m = strlen(monsterList);
        snprintf(unitList + u, sizeof unitList - u, "%s%d", i ? "," : "", units[i]);
        snprintf(monsterList + m, sizeof monsterList - m, "%s%d", i ? "," : "", monsters[i]);
    }
    writeLog("unit_split", "unit=%d from=%d units=%s monsters=%s player=%d battle=%d replay=%d", units[0], from, unitList, monsterList,
             (short)G16(RVA_UNIT_PLAYER + (size_t)units[0] * UNIT_SIZE), *(const unsigned char *)GAME_PTR(RVA_IN_BATTLE) != 0,
             *(const unsigned char *)GAME_PTR(RVA_BATTLE_IS_REPLAY) != 0);
}

static int splitMaxHpAnswer(int unit) {
    int from = split.monster, splitting = unit >= 0 && unit == split.unit, to[SPLIT_MAX], units[SPLIT_MAX], monsters[SPLIT_MAX], count = 1;
    split.unit = -1;
    int parts = splitting ? splitMonstersOf(from, to) : 0;
    if (!parts) return splitGame.maxHp(unit);
    size_t at = (size_t)unit * UNIT_SIZE;
    if (parts > 1) {
        G16(RVA_UNIT_MONSTER + at) = (short)from;
        splitGame.announce(unit, parts);
    }
    G16(RVA_UNIT_MONSTER + at) = (short)to[0];
    int hp = splitGame.maxHp(unit);
    G16(RVA_UNIT_HP + at) = (short)hp;
    units[0] = unit, monsters[0] = to[0];
    for (int i = 1; i < parts; i++) {
        const char *why = NULL;
        int made = makeSplitUnit(units, count, to[i], &why);
        if (made < 0) writeLogWarning("split_second_not_made", "unit=%d from=%d monster=%d number=%d reason=%s", unit, from, to[i], i + 1, why);
        else units[count] = made, monsters[count++] = to[i];
    }
    logUnitSplit(from, units, monsters, count);
    return hp;
}

// ---- The hooks -----------------------------------------------------------------------------------
static int gameSplitAbilityTotal(int unit, int ability, int add, char *out, int outIf, int *last) {
    return GAME_FN(int (*)(int, int, int, char *, int, int *), RVA_UNIT_ABILITY_TOTAL)(unit, ability, add, out, outIf, last);
}
static int gameSplitMaxHp(int unit) { return GAME_FN(int (*)(int), RVA_UNIT_MAX_HP)(unit); }
static int gameSplitNewUnit(int x, int y, int player, int commander, int monster) {
    return GAME_FN(int (*)(int, int, int, int, int), RVA_NEW_UNIT)(x, y, player, commander, monster);
}
static void gameSplitDeploy(int unit, int x, int y, int mode) {
    ((void (*)(int, int, int, int))siteEntry(SITE_BATTLE_DEPLOY_UNIT, GAME_PTR(RVA_BATTLE_DEPLOY_UNIT)))(unit, x, y, mode);
}

static const char *splitPartsWord(int parts) {
    static const char *const WORDS[SPLIT_MAX + 1] = {[2] = "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven",
                                                     "twelve", "thirteen", "fourteen", "fifteen", "sixteen"};
    return WORDS[parts];
}

static void gameSplitAnnounce(int unit, int parts) {
    if (!*(const unsigned char *)GAME_PTR(RVA_IN_BATTLE)) return;
    GAME_FN(void (*)(int, int, int, const char *, ...), RVA_BATTLE_LOG)
    (-999, unit, 2, "%.60s splits into %s", GAME_FN(const char *(*)(int), RVA_UNIT_SHOWN_NAME)(unit), splitPartsWord(parts));
    GAME_FN(void (*)(int, int), RVA_PLAY_SAMPLE)(SPLIT_SAMPLE, 0);
}

static void gameSplitSettle(int unit, int x, int y) {
    GAME_FN(void (*)(int), RVA_UNIT_FIT_TERRAIN)(unit);
    rebuildSquareArmyHook(x, y);
    GAME_FN(void (*)(void), RVA_RESET_SQUARE_CACHE)();
}

static int splitShapeHook(int unit, int ability, int add, char *out, int outIf, int *last) {
    return splitShapeAnswer(unit, splitGame.abilityTotal(unit, ability, add, out, outIf, last));
}

static int splitMaxHpHook(int unit) { return splitMaxHpAnswer(unit); }

static void wholeKillBegin(const CallInfo *call) { wholeKillUnit = (int)call->args[0]; }
static void wholeKillEnd(const CallInfo *call) { (void)call, wholeKillUnit = -1; }

static void splitNamesInit(void) {
    splitGame.abilityTotal = gameSplitAbilityTotal, splitGame.maxHp = gameSplitMaxHp, splitGame.newUnit = gameSplitNewUnit;
    splitGame.deploy = gameSplitDeploy, splitGame.announce = gameSplitAnnounce, splitGame.settle = gameSplitSettle;
    int calls = redirectBattleCall(RVA_FIRSTSHAPE_ABILITY_CALL, RVA_UNIT_ABILITY_TOTAL, (void *)splitShapeHook, "firstshape_ability") +
                redirectBattleCall(RVA_FIRSTSHAPE_MAX_HP_CALL, RVA_UNIT_MAX_HP, (void *)splitMaxHpHook, "firstshape_max_hp");
    int kills = apiObserve(SITE_KILL_UNIT, wholeKillBegin, wholeKillEnd);
    installBattleSummon();
    writeInstallLogFields("split_names_installed", calls + kills + (battleSummonState > 0), 4, "calls=%d kills=%d fights=%d", calls, kills,
                          battleSummonState > 0);
}
