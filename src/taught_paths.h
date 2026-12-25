#pragma once

#define ATTACK_TYPE_MELEE       1
#define ATTACK_TYPE_SPELL       3
#define SPELL_ATTACK_TYPES      0x8c048u
#define UNIT_PATHS_MAX          7
#define TAUGHT_LEVEL_MAX        9
#define TAUGHT_PATHS_PER_UNIT   32
#define TAUGHT_PATH_KEYS_MAX    1000

typedef struct {
    int type, weapon;
    long long value;
} UnitAttackRow;

static int isSpellAttackType(int type) { return type >= 0 && type < 20 && (SPELL_ATTACK_TYPES >> type & 1u); }

static int readMonsterAttackRows(const unsigned char *record, UnitAttackRow rows[MONSTER_ATTACK_MAX]) {
    int count = 0;
    for (; count < MONSTER_ATTACK_MAX; count++) {
        const unsigned char *row = record + MONSTER_ATTACKS + (size_t)count * MONSTER_ATTACK_SIZE;
        if (*(const int *)row < 1) break;
        rows[count].type = *(const int *)row;
        rows[count].weapon = *(const int *)(row + MONSTER_ATTACK_WEAPON);
        rows[count].value = *(const long long *)(row + MONSTER_ATTACK_VALUE);
    }
    return count;
}

// ---- Paths by name ------------------------------------------------------------------------------
typedef struct {
    char name[SPELL_PATH_NAME_MAX + 1];
    int vanilla;
    int number;
    unsigned hash;
} TaughtPathKey;

static TaughtPathKey taughtPathKeys[TAUGHT_PATH_KEYS_MAX];
static int taughtPathKeyCount;

static int taughtPathNumber(const char *name, int vanilla) {
    int first = vanilla ? 1 : VANILLA_SPELL_PATH_COUNT, last = vanilla ? VANILLA_SPELL_PATH_COUNT : spellPathTableSize();
    for (int p = first; p < last; p++) {
        const char *stable = spellPathStableName(p);
        if (stable && !strcasecmp(stable, name)) return p;
    }
    return -1;
}

static int addTaughtPathKey(const char *name, int vanilla) {
    for (int k = 0; k < taughtPathKeyCount; k++)
        if (taughtPathKeys[k].vanilla == vanilla && !strcasecmp(taughtPathKeys[k].name, name)) return k;
    if (taughtPathKeyCount >= TAUGHT_PATH_KEYS_MAX) return -1;
    TaughtPathKey *key = &taughtPathKeys[taughtPathKeyCount];
    snprintf(key->name, sizeof key->name, "%s", name);
    key->vanilla = vanilla;
    key->number = taughtPathNumber(name, vanilla);
    unsigned h = vanilla ? 2166136261u : 2166136261u ^ 0x5bd1e995u;
    for (const char *c = key->name; *c; c++) h = (h ^ (unsigned char)(*c >= 'A' && *c <= 'Z' ? *c - 'A' + 'a' : *c)) * 16777619u;
    key->hash = h;
    return taughtPathKeyCount++;
}

static int taughtPathKeyOf(int path) {
    const char *name = spellPathStableName(path);
    return name && name[0] ? addTaughtPathKey(name, path < VANILLA_SPELL_PATH_COUNT) : -1;
}

static int taughtPathKeyByHash(unsigned hash) {
    for (int k = 0; k < taughtPathKeyCount; k++)
        if (taughtPathKeys[k].hash == hash) return k;
    return -1;
}

static void resolveTaughtPathKeys(int level) {
    if (level != 2) return;
    for (int k = 0; k < taughtPathKeyCount; k++) taughtPathKeys[k].number = taughtPathNumber(taughtPathKeys[k].name, taughtPathKeys[k].vanilla);
}

// ---- The store ----------------------------------------------------------------------------------
typedef struct {
    short key;
    unsigned char level;
    unsigned char removed;
    unsigned char learned;
    unsigned char kept;
} TaughtPath;

typedef struct {
    TaughtPath *list;
    int count, capacity;
    int active;
    int holderAt;
} TaughtPathList;

typedef struct {
    TaughtPath *list;
    int count, capacity;
    unsigned round;
} ParkedTaughtPaths;

static TaughtPathList *unitTaughtPaths;
static ParkedTaughtPaths *parkedTaughtPaths;
static int *taughtPathHolders, taughtPathHolderCount;
static unsigned taughtPathRound = 1;
static unsigned char *changedTaughtPathBits;
static int changedTaughtPathUnits;

static int ensureTaughtPathStore(void) {
    if (unitTaughtPaths) return 1;
    TaughtPathList *lists = calloc(UNIT_TABLE_MAX, sizeof *lists);
    ParkedTaughtPaths *parked = calloc(UNIT_TABLE_MAX, sizeof *parked);
    int *holders = calloc(UNIT_TABLE_MAX, sizeof *holders);
    unsigned char *bits = calloc(UNIT_TABLE_MAX / 8 + 1, 1);
    if (!lists || !parked || !holders || !bits) {
        free(lists), free(parked), free(holders), free(bits);
        writeLogError("taught_paths_store_failed", "reason=out_of_memory units=%d", UNIT_TABLE_MAX);
        return 0;
    }
    unitTaughtPaths = lists, parkedTaughtPaths = parked, taughtPathHolders = holders, changedTaughtPathBits = bits;
    return 1;
}

static int taughtUnitInRange(int unit) { return unitTaughtPaths && unit >= 0 && unit < UNIT_TABLE_MAX; }

static int unitTaughtPathCount(int unit) { return taughtUnitInRange(unit) ? unitTaughtPaths[unit].count : 0; }

static int unitHasTaughtPaths(int unit) { return taughtUnitInRange(unit) && unitTaughtPaths[unit].active > 0; }

static int unitWearsPath(int unit);
static int transformsWatched(int unit);
static void checkTaughtPathTransform(int unit);
static void addWornPathsToRows(int unit, UnitAttackRow rows[MONSTER_ATTACK_MAX], int *count);
static int unitPathsDiffer(int unit) {
    if (transformsWatched(unit)) checkTaughtPathTransform(unit);
    return unitHasTaughtPaths(unit) || unitWearsPath(unit);
}

static int isTaughtPathActive(const TaughtPath *t) { return t->level > 0 || t->removed; }

static TaughtPath *unitTaughtPath(int unit, int key) {
    for (int i = 0; i < unitTaughtPathCount(unit); i++)
        if (unitTaughtPaths[unit].list[i].key == key) return &unitTaughtPaths[unit].list[i];
    return NULL;
}

static void removeTaughtPathAt(int unit, int i) {
    TaughtPathList *l = &unitTaughtPaths[unit];
    l->active -= isTaughtPathActive(&l->list[i]);
    memmove(&l->list[i], &l->list[i + 1], (size_t)(l->count - i - 1) * sizeof l->list[0]);
    if (--l->count) return;
    int last = taughtPathHolders[--taughtPathHolderCount];
    taughtPathHolders[l->holderAt] = last;
    unitTaughtPaths[last].holderAt = l->holderAt;
}

static int setTaughtPath(int unit, TaughtPath entry) {
    if (!taughtUnitInRange(unit)) return 0;
    TaughtPathList *l = &unitTaughtPaths[unit];
    int at = 0;
    while (at < l->count && l->list[at].key != entry.key) at++;
    if (!isTaughtPathActive(&entry) && !entry.learned) {
        if (at < l->count) removeTaughtPathAt(unit, at);
        return 1;
    }
    if (at < l->count) {
        l->active += isTaughtPathActive(&entry) - isTaughtPathActive(&l->list[at]);
        l->list[at] = entry;
        return 1;
    }
    if (l->count >= TAUGHT_PATHS_PER_UNIT) {
        int old = 0;
        while (old < l->count && isTaughtPathActive(&l->list[old])) old++;
        if (old == l->count) return 0;
        removeTaughtPathAt(unit, old);
    }
    if (!growList((void **)&l->list, &l->capacity, l->count + 1, sizeof l->list[0])) {
        writeLogError("taught_path_dropped", "reason=out_of_memory unit=%d path=%.32s", unit, taughtPathKeys[entry.key].name);
        return 0;
    }
    if (!l->count) l->holderAt = taughtPathHolderCount, taughtPathHolders[taughtPathHolderCount++] = unit;
    l->list[l->count++] = entry;
    l->active += isTaughtPathActive(&entry);
    return 1;
}

static void noteTaughtPathUnit(int unit);
static void clearUnitTaughtPaths(int unit) {
    while (unitTaughtPathCount(unit)) removeTaughtPathAt(unit, unitTaughtPaths[unit].count - 1);
}

static void moveUnitTaughtPaths(int from, int to) {
    if (!taughtUnitInRange(from) || !taughtUnitInRange(to) || from == to) return;
    clearUnitTaughtPaths(to);
    for (int i = 0; i < unitTaughtPaths[from].count; i++) setTaughtPath(to, unitTaughtPaths[from].list[i]);
    if (unitTaughtPaths[from].count) noteTaughtPathUnit(from), noteTaughtPathUnit(to);
    clearUnitTaughtPaths(from);
}

static void noteTaughtPathUnit(int unit) {
    if (!taughtUnitInRange(unit) || changedTaughtPathBits[unit / 8] & 1 << unit % 8) return;
    changedTaughtPathBits[unit / 8] |= (unsigned char)(1 << unit % 8);
    changedTaughtPathUnits++;
}

static void forgetChangedTaughtPathUnits(void) {
    if (changedTaughtPathUnits) memset(changedTaughtPathBits, 0, UNIT_TABLE_MAX / 8 + 1);
    changedTaughtPathUnits = 0;
}

static void unwatchUnitForm(int unit);
static int upgradedUnit = -1;
static void settleUpgradedUnit(void);
static void forgetPathNotices(void);
static void forgetItemsGoneInFight(void);

static void clearAllTaughtPaths(void) {
    upgradedUnit = -1;
    forgetPathNotices();
    forgetItemsGoneInFight();
    while (taughtPathHolderCount) clearUnitTaughtPaths(taughtPathHolders[0]);
    forgetChangedTaughtPathUnits();
}

// ---- A unit's slot: new units, a fight's parked units -------------------------------------------
static void lendTaughtPathSlot(int unit) {
    unwatchUnitForm(unit);
    settleUpgradedUnit();
    clearUnitTaughtPaths(unit);
}

static int afflictionUnitInUse(int unit);
static int formsWatched;
static short *formsBefore;
static void unwatchFreedUnits(void);

static void clearFreedTaughtPathSlots(int monster) {
    settleUpgradedUnit();
    int unique = (taughtPathHolderCount || formsWatched) && monsterRecord(monster) && monsterAbility(monster, MONSTER_ABILITY_UNIQUE) > 0;
    int taken = unique ? uniqueGroupSearch(monster, -1) : -1;
    for (int i = taughtPathHolderCount - 1; i >= 0; i--) {
        int unit = taughtPathHolders[i];
        if (unit == taken || !afflictionUnitInUse(unit)) clearUnitTaughtPaths(unit);
    }
    unwatchUnitForm(taken);
    unwatchFreedUnits();
}

static void parkUnitTaughtPaths(int unit) {
    settleUpgradedUnit();
    if (!taughtUnitInRange(unit)) return;
    ParkedTaughtPaths *p = &parkedTaughtPaths[unit];
    const TaughtPathList *l = &unitTaughtPaths[unit];
    if (l->count && !growList((void **)&p->list, &p->capacity, l->count, sizeof p->list[0])) {
        writeLogError("taught_paths_park_failed", "reason=out_of_memory unit=%d", unit);
        p->round = 0;
        return;
    }
    if (l->count) memcpy(p->list, l->list, (size_t)l->count * sizeof l->list[0]);
    p->count = l->count;
    p->round = taughtPathRound;
}

static void returnTaughtPathSlot(int unit) {
    if (!taughtUnitInRange(unit) || parkedTaughtPaths[unit].round != taughtPathRound) return;
    ParkedTaughtPaths *p = &parkedTaughtPaths[unit];
    clearUnitTaughtPaths(unit);
    for (int i = 0; i < p->count; i++) setTaughtPath(unit, p->list[i]);
    p->round = 0;
}

static void endTaughtPathRound(void) {
    if (!++taughtPathRound) taughtPathRound = 1;
}

// ---- Monsters that keep a unit's paths (keepspellpaths) -----------------------------------------
static unsigned char *monsterKeepPaths;
static int monsterKeepPathSize, keepPathMonsterCount;

static int monsterKeepsPaths(int monster) {
    return keepPathMonsterCount && monster >= 0 && monster < monsterKeepPathSize && monsterKeepPaths[monster];
}

static int setMonsterKeepsPaths(int monster, int on) {
    if (!monsterKeepPaths) {
        if (!on) return 1;
        int records = tableRecords(TABLE_MONSTER);
        if (!(monsterKeepPaths = calloc((size_t)records, 1))) return 0;
        monsterKeepPathSize = records;
    }
    if (monster < 0 || monster >= monsterKeepPathSize) return 0;
    keepPathMonsterCount += (on != 0) - monsterKeepPaths[monster];
    monsterKeepPaths[monster] = (unsigned char)(on != 0);
    return 1;
}

static void copyMonsterKeepsPaths(int source, int target) {
    if (target >= 0) setMonsterKeepsPaths(target, monsterKeepsPaths(source));
}
static void clearMonsterKeepsPaths(int monster) {
    if (monster >= 0) setMonsterKeepsPaths(monster, 0);
}

static void keepPathsBeforePass(int level) {
    if (level != 2 || !monsterKeepPaths) return;
    memset(monsterKeepPaths, 0, (size_t)monsterKeepPathSize);
    keepPathMonsterCount = 0;
}

// ---- Transforms: the unit ends with its new form's paths ----------------------------------------
typedef struct { int unit; short monster, death; } TransformWatch;
static TransformWatch *transformWatches;
static int transformWatchCount, transformWatchCapacity;
static int transformDepth;

static short taughtUnitMonster(int unit) { return (short)G16(RVA_UNIT_MONSTER + (size_t)unit * UNIT_SIZE); }

static void addTransformWatch(int unit, int death) {
    if (!growList((void **)&transformWatches, &transformWatchCapacity, transformWatchCount + 1, sizeof transformWatches[0])) {
        writeLogError("taught_paths_transform", "reason=out_of_memory unit=%d", unit);
        return;
    }
    transformWatches[transformWatchCount++] = (TransformWatch){unit, taughtUnitMonster(unit), (short)death};
}

static void watchTransformUnit(int unit) {
    if (unitHasTaughtPaths(unit) || (keepPathMonsterCount && taughtUnitInRange(unit))) addTransformWatch(unit, 0);
}

static int transformsWatched(int unit) { return transformWatchCount || formsWatched || (unit >= 0 && unit == upgradedUnit); }

static void watchAllForms(void) {
    if (!keepPathMonsterCount || formsWatched || !unitTaughtPaths) return;
    if (!formsBefore && !(formsBefore = malloc(UNIT_TABLE_MAX * sizeof *formsBefore))) {
        writeLogError("taught_paths_transform", "reason=out_of_memory units=%d", UNIT_TABLE_MAX);
        return;
    }
    int last = G32(RVA_UNIT_COUNT);
    for (int u = 0; u < UNIT_TABLE_MAX; u++) formsBefore[u] = u <= last && afflictionUnitInUse(u) ? taughtUnitMonster(u) : -1;
    formsWatched = transformDepth;
}

static void unwatchUnitForm(int unit) {
    if (unit < 0 || unit >= UNIT_TABLE_MAX) return;
    if (formsWatched) formsBefore[unit] = -1;
    for (int i = 0; i < transformWatchCount; i++)
        if (transformWatches[i].unit == unit) transformWatches[i].unit = -1;
    if (unit == upgradedUnit) upgradedUnit = -1;
}

static void unwatchFreedUnits(void) {
    for (int i = 0; i < transformWatchCount; i++)
        if (transformWatches[i].unit >= 0 && !afflictionUnitInUse(transformWatches[i].unit)) transformWatches[i].unit = -1;
    for (int u = 0; formsWatched && u < UNIT_TABLE_MAX; u++)
        if (formsBefore[u] >= 0 && !afflictionUnitInUse(u)) formsBefore[u] = -1;
}

#define ANY_UNIT -2
static int beginTaughtPathTransform(int unit) {
    int start = transformWatchCount;
    transformDepth++;
    if (unit != ANY_UNIT) watchTransformUnit(unit);
    else {
        for (int i = 0; i < taughtPathHolderCount; i++) watchTransformUnit(taughtPathHolders[i]);
        watchAllForms();
    }
    return start;
}

static int dropUnitTaughtPaths(int unit) {
    int dropped = 0;
    for (int i = unitTaughtPathCount(unit) - 1; i >= 0; i--) {
        TaughtPath t = unitTaughtPaths[unit].list[i];
        if (!isTaughtPathActive(&t)) continue;
        t.level = t.removed = t.kept = 0;
        setTaughtPath(unit, t);
        dropped++;
    }
    unitsChangeEpoch++;
    noteTaughtPathUnit(unit);
    return dropped;
}

static void endTaughtPathsAtDeath(int unit, const char *reason) {
    int count = unitTaughtPathCount(unit);
    if (!count) return;
    clearUnitTaughtPaths(unit);
    unitsChangeEpoch++;
    noteTaughtPathUnit(unit);
    writeLog("taught_paths_ended", "reason=%s unit=%d paths=%d", reason, unit, count);
}

#define LEGION_OF_GODS_NAME "Legion of Gods"
static int unitBecameLegionOfGods(int unit, int before) {
    int after = taughtUnitMonster(unit);
    const unsigned char *m = after != before ? monsterRecord(after) : NULL;
    unsigned long long word;
    memcpy(&word, gameBase + RVA_UNITS + (size_t)unit * UNIT_SIZE, sizeof word);
    return m && !word && !strcmp((const char *)m, LEGION_OF_GODS_NAME);
}

static void keepUnitTaughtPaths(int unit, int from, const char *reason);

static void endUnitForm(int unit, int from, const char *reason) {
    if (monsterKeepsPaths(taughtUnitMonster(unit))) {
        keepUnitTaughtPaths(unit, from, reason);
        return;
    }
    if (!unitHasTaughtPaths(unit)) return;
    int dropped = dropUnitTaughtPaths(unit);
    writeLog("taught_paths_ended", "reason=%s unit=%d from=%d to=%d paths=%d", reason, unit, from, taughtUnitMonster(unit), dropped);
}

static void checkTaughtPathTransform(int unit) {
    if (unit >= 0 && unit == upgradedUnit) settleUpgradedUnit();
    if (!taughtUnitInRange(unit)) return;
    int from = -1, now = taughtUnitMonster(unit), died = 0;
    if (formsWatched && formsBefore[unit] >= 0 && formsBefore[unit] != now) from = formsBefore[unit], formsBefore[unit] = (short)now;
    for (int i = 0; i < transformWatchCount; i++)
        if (transformWatches[i].unit == unit && transformWatches[i].monster != now) {
            if (!transformWatches[i].death) from = transformWatches[i].monster, transformWatches[i].monster = (short)now;
            else died |= unitBecameLegionOfGods(unit, transformWatches[i].monster);
        }
    if (died) endTaughtPathsAtDeath(unit, "legion_of_gods");
    else if (from >= 0) endUnitForm(unit, from, "transform");
}

static void endTaughtPathTransform(int start) {
    for (int i = start; i < transformWatchCount; i++) checkTaughtPathTransform(transformWatches[i].unit);
    if (formsWatched == transformDepth) {
        for (int u = 0; u < UNIT_TABLE_MAX; u++)
            if (formsBefore[u] >= 0 && formsBefore[u] != taughtUnitMonster(u) && afflictionUnitInUse(u)) checkTaughtPathTransform(u);
        formsWatched = 0;
    }
    transformWatchCount = start;
    transformDepth--;
}

static int upgradedFrom;
static void settleUpgradedUnit(void) {
    int unit = upgradedUnit;
    if (unit >= 0 && !afflictionUnitInUse(unit)) upgradedUnit = -1;
    if (upgradedUnit < 0 || taughtUnitMonster(unit) == upgradedFrom) return;
    upgradedUnit = -1;
    endUnitForm(unit, upgradedFrom, "recruit_upgrade");
}

static void forgetUpgradedUnit(void) {
    settleUpgradedUnit();
    upgradedUnit = -1;
}

// ---- Simulacrum: the copy has its caster's paths ------------------------------------------------
static int simulacrumCaster = -1;
static int simulacrumUnit = -1;

static void settleSimulacrumUnit(void) {
    int unit = simulacrumUnit;
    simulacrumUnit = -1;
    if (unit < 0) return;
    unsigned long long bits;
    memcpy(&bits, gameBase + RVA_UNIT_BENEFIT_BITS + (size_t)unit * UNIT_SIZE, sizeof bits);
    if (!(bits & UNIT_BENEFIT_SIMULACRUM)) {
        clearUnitTaughtPaths(unit);
        return;
    }
    unitsChangeEpoch++;
    noteTaughtPathUnit(unit);
    writeLog("taught_paths_copied", "reason=simulacrum from=%d to=%d paths=%d", simulacrumCaster, unit, unitTaughtPathCount(unit));
}

static void giveSimulacrumTaughtPaths(int unit) {
    if (simulacrumCaster < 0) return;
    const unsigned char *made = monsterRecord(taughtUnitMonster(unit)), *own = monsterRecord(taughtUnitMonster(simulacrumCaster));
    if (!made || !own || strcmp((const char *)made, (const char *)own)) return;
    settleSimulacrumUnit();
    if (unit == simulacrumCaster || !unitTaughtPathCount(simulacrumCaster)) return;
    for (int i = 0; i < unitTaughtPathCount(simulacrumCaster); i++) setTaughtPath(unit, unitTaughtPaths[simulacrumCaster].list[i]);
    simulacrumUnit = unit;
}

// ---- Known spells the game replaces -------------------------------------------------------------
static const short *knownSpellsOf(int unit) { return (const short *)GAME_PTR(RVA_UNIT_KNOWN_SPELLS + (size_t)unit * UNIT_SIZE); }
static const short *memorizedSpellsOf(int unit) { return (const short *)GAME_PTR(RVA_UNIT_MEMORIZED_SPELLS + (size_t)unit * UNIT_SIZE); }
static int gameAddKnownSpell(int unit, int spell) { return GAME_FN(int (*)(int, int), RVA_ADD_KNOWN_SPELL)(unit, spell); }
static int (*addKnownSpell)(int unit, int spell) = gameAddKnownSpell;

static int countPathSpells(const short *spells, int most, int path, int level) {
    int count = 0;
    for (int i = 0; i < most && spells[i] >= 0; i++) count += spellSlot(spells[i])->path == path && spellSlot(spells[i])->level <= level;
    return count;
}

static int countFreeKnownSpells(const short *known) {
    int count = 0;
    while (count < UNIT_KNOWN_SPELLS_MAX && known[count] >= 0) count++;
    return UNIT_KNOWN_SPELLS_MAX - count;
}

static struct PathSpellsKept { int unit, count; short spells[UNIT_KNOWN_SPELLS_MAX]; } pathSpellsKept = {.unit = -1};

static int unitLearnedPath(int unit, int path) {
    for (int i = 0; i < unitTaughtPathCount(unit); i++) {
        const TaughtPath *t = &unitTaughtPaths[unit].list[i];
        if (t->learned && taughtPathKeys[t->key].number == path) return 1;
    }
    return 0;
}

static int unitOwnSpellRows(int unit, UnitAttackRow rows[MONSTER_ATTACK_MAX]);
static int bestSpellRowLevel(const UnitAttackRow *rows, int count, int path);
static void keepPathSpells(int unit, int monster) {
    pathSpellsKept.unit = unit, pathSpellsKept.count = 0;
    int keeps = monsterKeepsPaths(monster) && taughtUnitInRange(unit);
    if (!unitTaughtPathCount(unit) && !keeps) return;
    UnitAttackRow rows[MONSTER_ATTACK_MAX];
    int count = keeps ? unitOwnSpellRows(unit, rows) : 0;
    const short *known = knownSpellsOf(unit);
    for (int s = 0; s < UNIT_KNOWN_SPELLS_MAX && known[s] >= 0; s++) {
        int path = spellSlot(known[s])->path;
        if (unitLearnedPath(unit, path) || bestSpellRowLevel(rows, count, path) > 0) pathSpellsKept.spells[pathSpellsKept.count++] = known[s];
    }
}

static int countLevelSpells(const short *spells, int most, int path, int level) {
    return countPathSpells(spells, most, path, level) - countPathSpells(spells, most, path, level - 1);
}

static int returnPathSpells(int unit) {
    if (unit != pathSpellsKept.unit) return 0;
    int back = 0, full = 0;
    for (int s = 0; s < pathSpellsKept.count; s++) {
        int path = spellSlot(pathSpellsKept.spells[s])->path, level = spellSlot(pathSpellsKept.spells[s])->level;
        if (countLevelSpells(knownSpellsOf(unit), UNIT_KNOWN_SPELLS_MAX, path, level) >= countLevelSpells(pathSpellsKept.spells, pathSpellsKept.count, path, level)) continue;
        int at = addKnownSpell(unit, pathSpellsKept.spells[s]);
        back += at >= 0, full += at == -1;
    }
    if (back || full) writeLog("taught_path_spells_returned", "unit=%d monster=%d spells=%d full=%d", unit, taughtUnitMonster(unit), back, full);
    return back;
}

// ---- The unit's spell rows ----------------------------------------------------------------------
static int spellRowLevel(const UnitAttackRow *row) { return (int)row->value; }

static int countSpellRowPaths(const UnitAttackRow *rows, int count) {
    int paths = 0;
    for (int r = 0; r < count; r++) {
        int seen = !isSpellAttackType(rows[r].type);
        for (int e = 0; e < r && !seen; e++) seen = isSpellAttackType(rows[e].type) && rows[e].weapon == rows[r].weapon;
        paths += !seen;
    }
    return paths;
}

static int addSpellPathToRows(UnitAttackRow rows[MONSTER_ATTACK_MAX], int *count, int path, int level, int most) {
    int has = 0;
    for (int r = 0; r < *count; r++) {
        if (!isSpellAttackType(rows[r].type) || rows[r].weapon != path) continue;
        has = 1;
        if (spellRowLevel(&rows[r]) < level) rows[r].value = (rows[r].value & ~0xffffffffLL) | (unsigned)level;
    }
    if (has) return 1;
    if (*count >= MONSTER_ATTACK_MAX || countSpellRowPaths(rows, *count) >= most) return 0;
    rows[(*count)++] = (UnitAttackRow){ATTACK_TYPE_SPELL, path, level};
    return 1;
}

static void addTaughtPathsToRows(int unit, UnitAttackRow rows[MONSTER_ATTACK_MAX], int *count) {
    if (!unitHasTaughtPaths(unit)) return;
    const TaughtPathList *l = &unitTaughtPaths[unit];
    int kept = 0;
    for (int r = 0; r < *count; r++) {
        int removed = 0;
        for (int i = 0; i < l->count && isSpellAttackType(rows[r].type); i++)
            removed |= l->list[i].removed && taughtPathKeys[l->list[i].key].number == rows[r].weapon;
        if (!removed) rows[kept++] = rows[r];
    }
    *count = kept;
    for (int kept = 1; kept >= 0; kept--)
        for (int i = 0; i < l->count; i++) {
            int path = taughtPathKeys[l->list[i].key].number;
            if (l->list[i].level && l->list[i].kept == kept && path >= 0)
                addSpellPathToRows(rows, count, path, l->list[i].level, kept ? MONSTER_ATTACK_MAX : UNIT_PATHS_MAX);
        }
}

static void applyOwnTaughtPaths(int unit, UnitAttackRow rows[MONSTER_ATTACK_MAX], int *count) {
    if (transformsWatched(unit)) checkTaughtPathTransform(unit);
    addTaughtPathsToRows(unit, rows, count);
}

static void applyTaughtPaths(int unit, UnitAttackRow rows[MONSTER_ATTACK_MAX], int *count) {
    applyOwnTaughtPaths(unit, rows, count);
    addWornPathsToRows(unit, rows, count);
}

static int unitOwnSpellRows(int unit, UnitAttackRow rows[MONSTER_ATTACK_MAX]) {
    const unsigned char *record = monsterRecord(taughtUnitMonster(unit));
    if (!record) return -1;
    int count = readMonsterAttackRows(record, rows);
    applyOwnTaughtPaths(unit, rows, &count);
    return count;
}

static int unitSpellRows(int unit, UnitAttackRow rows[MONSTER_ATTACK_MAX]) {
    int count = unitOwnSpellRows(unit, rows);
    if (count >= 0) addWornPathsToRows(unit, rows, &count);
    return count;
}

static int bestSpellRowLevel(const UnitAttackRow *rows, int count, int path) {
    int best = 0;
    for (int r = 0; r < count; r++)
        if (isSpellAttackType(rows[r].type) && (path == -1 || rows[r].weapon == path) && spellRowLevel(&rows[r]) > best) best = spellRowLevel(&rows[r]);
    return best;
}

static void keepUnitTaughtPaths(int unit, int from, const char *reason) {
    UnitAttackRow old[MONSTER_ATTACK_MAX], own[MONSTER_ATTACK_MAX];
    int oldCount = readMonsterAttackRows(monsterRecord(from), old), ownCount = readMonsterAttackRows(monsterRecord(taughtUnitMonster(unit)), own), kept = 0;
    addTaughtPathsToRows(unit, old, &oldCount);
    for (int i = unitTaughtPathCount(unit) - 1; i >= 0; i--) {
        TaughtPath t = unitTaughtPaths[unit].list[i];
        int number = taughtPathKeys[t.key].number;
        t.removed = 0, t.kept = t.level && (number < 0 || t.level > bestSpellRowLevel(own, ownCount, number));
        if (!t.kept) t.level = 0;
        kept += t.kept;
        setTaughtPath(unit, t);
    }
    for (int r = 0; r < oldCount; r++) {
        int path = old[r].weapon, level = isSpellAttackType(old[r].type) ? bestSpellRowLevel(old, oldCount, path) : 0, key = level > 0 ? taughtPathKeyOf(path) : -1;
        if (level > TAUGHT_LEVEL_MAX) level = TAUGHT_LEVEL_MAX;
        if (key < 0 || level <= bestSpellRowLevel(own, ownCount, path)) continue;
        TaughtPath *entry = unitTaughtPath(unit, key), t = entry ? *entry : (TaughtPath){.key = (short)key};
        if (t.kept && t.level >= level) continue;
        kept += !t.kept;
        t.level = (unsigned char)level, t.kept = 1;
        if (t.learned < level) t.learned = (unsigned char)level;
        if (setTaughtPath(unit, t)) continue;
        writeLogWarning("taught_path_dropped", "reason=too_many_entries unit=%d path=%.32s", unit, taughtPathKeys[key].name);
        kept--;
    }
    unitsChangeEpoch++;
    noteTaughtPathUnit(unit);
    writeLog("taught_paths_kept", "reason=%s unit=%d from=%d to=%d paths=%d", reason, unit, from, taughtUnitMonster(unit), kept);
}

// ---- The game's readers of a unit's spell rows --------------------------------------------------
typedef int (*UnitPathFn)(int unit, int path);
typedef int (*UnitFn)(int unit);
typedef int (*UnitStrengthFn)(int unit, int monster, int hp);
static UnitPathFn gameUnitPathLevel, gameUnitSpellWeaponLevel;
static UnitFn gameUnitFirstSpellPath;
static int gameHasSpellAttack(int unit) { return GAME_FN(UnitFn, RVA_UNIT_HAS_SPELL_ATTACK)(unit); }
static UnitFn gameUnitHasSpellAttack = gameHasSpellAttack;
static UnitStrengthFn gameUnitStrengthCore;
static UnitPathFn unitPathBonus = unitPathBonusThroughSite;

static void (*gameLearnStartSpells)(int unit);
static int taughtLevelUnhidden(int unit, int path, int level) {
    UnitAttackRow own[MONSTER_ATTACK_MAX];
    int mine = bestSpellRowLevel(own, unitOwnSpellRows(unit, own), path);
    return mine > level ? mine : level;
}

static int taughtSpellWeaponLevel(int unit, int path) {
    if (!unitPathsDiffer(unit)) return gameUnitSpellWeaponLevel(unit, path);
    UnitAttackRow rows[MONSTER_ATTACK_MAX];
    int count = unitSpellRows(unit, rows);
    if (count < 0) return gameUnitSpellWeaponLevel(unit, path);
    int best = bestSpellRowLevel(rows, count, path);
    return transformDepth || startSpellsRunning ? taughtLevelUnhidden(unit, path, best) : best;
}

static int taughtPathLevel(int unit, int path) {
    if (!unitPathsDiffer(unit)) return gameUnitPathLevel(unit, path);
    UnitAttackRow rows[MONSTER_ATTACK_MAX];
    int count = unitSpellRows(unit, rows);
    if (count < 0) return gameUnitPathLevel(unit, path);
    int best = bestSpellRowLevel(rows, count, path);
    if (startSpellsRunning) best = taughtLevelUnhidden(unit, path, best);
    if (!best) return 0;
    best += unitPathBonus(unit, path);
    return best > 0 ? best : 0;
}

static void taughtStartSpellsHook(int unit) {
    startSpellsRunning++;
    gameLearnStartSpells(unit);
    startSpellsRunning--;
}

static int unitFirstSpellPathHook(int unit) {
    if (!unitPathsDiffer(unit)) return gameUnitFirstSpellPath(unit);
    UnitAttackRow rows[MONSTER_ATTACK_MAX];
    int count = unitSpellRows(unit, rows);
    if (count < 0) return gameUnitFirstSpellPath(unit);
    for (int r = 0; r < count; r++)
        if (isSpellAttackType(rows[r].type)) return rows[r].weapon;
    return -1;
}

static int unitHasSpellAttackHook(int unit) {
    if (!unitPathsDiffer(unit)) return gameUnitHasSpellAttack(unit);
    UnitAttackRow rows[MONSTER_ATTACK_MAX];
    int count = unitSpellRows(unit, rows);
    for (int r = 0; r < count && rows[r].weapon >= 0; r++)
        if (isSpellAttackType(rows[r].type) || rows[r].type == 2 || rows[r].type == 5) return 1;
    return 0;
}

static int unitStrengthCoreHook(int unit, int monster, int hp) {
    if (!unitPathsDiffer(unit) || (monster >= 0 && monster != taughtUnitMonster(unit))) return gameUnitStrengthCore(unit, monster, hp);
    UnitAttackRow rows[MONSTER_ATTACK_MAX];
    int count = unitSpellRows(unit, rows);
    if (count < 0) return gameUnitStrengthCore(unit, monster, hp);
    unsigned char *attacks = monsterRecord(taughtUnitMonster(unit)) + MONSTER_ATTACKS, kept[MONSTER_ATTACK_MAX * MONSTER_ATTACK_SIZE];
    memcpy(kept, attacks, sizeof kept);
    memset(attacks, 0, sizeof kept);
    for (int r = 0; r < count; r++) {
        long long row[3] = {rows[r].type, rows[r].weapon, rows[r].value};
        memcpy(attacks + (size_t)r * MONSTER_ATTACK_SIZE, row, sizeof row);
    }
    int strength = gameUnitStrengthCore(unit, monster, hp);
    memcpy(attacks, kept, sizeof kept);
    return strength;
}
_Static_assert(MONSTER_ATTACK_SIZE == 3 * sizeof(long long), "an attack row is its type, weapon and value");

// ---- The level readers' hooks, shared with the test field ---------------------------------------
static UnitPathFn testFieldPathLevel, testFieldSpellWeaponLevel;
static int unitPathLevelHook(int unit, int path) { return testFieldPathLevel ? testFieldPathLevel(unit, path) : taughtPathLevel(unit, path); }
static int unitSpellWeaponLevelHook(int unit, int path) {
    return testFieldSpellWeaponLevel ? testFieldSpellWeaponLevel(unit, path) : taughtSpellWeaponLevel(unit, path);
}

static int taughtPathsState;
static struct {
    int pathLevel, spellLevel;
#ifdef __APPLE__
    UnitPathFn expansionLevel;
#endif
} unitLevelHooks;

// @platform-split unit_spell_level: Windows hooks the spell level reader's entry; Mac points its callers at the hook (macHookCalls), and spell_path_expansion.h's reads through its function pointer
static int installUnitLevelHooks(void) {
    void *pathLevel = gameBase + RVA_UNIT_PATH_LEVEL;
    if (!unitLevelHooks.pathLevel)
        unitLevelHooks.pathLevel = fanpatchHookCreate(pathLevel, (void *)unitPathLevelHook, (void **)&gameUnitPathLevel) && fanpatchHookEnable(pathLevel, 1);
#ifdef __APPLE__
    if (!unitLevelHooks.spellLevel) {
        gameUnitSpellWeaponLevel = GAME_FN(UnitPathFn, RVA_UNIT_SPELL_WEAPON_LEVEL);
        unitLevelHooks.spellLevel = macHookCalls(RVA_UNIT_SPELL_WEAPON_LEVEL, (void *)unitSpellWeaponLevelHook, "unit_spell_weapon_level") > 0;
        if (unitLevelHooks.spellLevel) unitLevelHooks.expansionLevel = unitSpellWeaponLevel, unitSpellWeaponLevel = unitSpellWeaponLevelHook;
    }
#else
    void *spellLevel = gameBase + RVA_UNIT_SPELL_WEAPON_LEVEL;
    if (!unitLevelHooks.spellLevel)
        unitLevelHooks.spellLevel = fanpatchHookCreate(spellLevel, (void *)unitSpellWeaponLevelHook, (void **)&gameUnitSpellWeaponLevel) && fanpatchHookEnable(spellLevel, 1);
#endif
    return unitLevelHooks.pathLevel && unitLevelHooks.spellLevel;
}

static int returnUnitLevelHooks(void) {
    testFieldPathLevel = testFieldSpellWeaponLevel = NULL;
    if (taughtPathsState > 0) return 1;
    if (unitLevelHooks.pathLevel && fanpatchHookEnable(gameBase + RVA_UNIT_PATH_LEVEL, 0)) unitLevelHooks.pathLevel = 0;
#ifdef __APPLE__
    if (unitLevelHooks.spellLevel) {
        unitSpellWeaponLevel = unitLevelHooks.expansionLevel;
        if (macRestoreCalls(RVA_UNIT_SPELL_WEAPON_LEVEL, (void *)unitSpellWeaponLevelHook, "unit_spell_weapon_level")) unitLevelHooks.spellLevel = 0;
    }
#else
    if (unitLevelHooks.spellLevel && fanpatchHookEnable(gameBase + RVA_UNIT_SPELL_WEAPON_LEVEL, 0)) unitLevelHooks.spellLevel = 0;
#endif
    return !unitLevelHooks.pathLevel && !unitLevelHooks.spellLevel;
}

// ---- Teaching and taking off --------------------------------------------------------------------
static int replayLoadingUnits(void);
static void gameLearnPathSpells(int unit, int path, int level) { GAME_FN(void (*)(int, int, int), RVA_LEARN_PROMOTION_SPELLS)(unit, path, level); }
static void gameChooseMemorized(int unit) {
    if (chooseMemorized) chooseMemorized(unit);
    else GAME_FN(void (*)(int), RVA_CHOOSE_MEMORIZED)(unit);
}
static void (*learnPathSpells)(int unit, int path, int level) = gameLearnPathSpells;
static void (*choosePathMemorized)(int unit) = gameChooseMemorized;

static void learnTaughtPathSpells(int unit, int key, int before, int now) {
    int path = taughtPathKeys[key].number;
    TaughtPath *entry = unitTaughtPath(unit, key), t = entry ? *entry : (TaughtPath){.key = (short)key};
    for (int level = (t.learned > before ? t.learned : before) + 1; level <= now; level++) learnPathSpells(unit, path, level);
    if (now > t.learned && now > before) {
        t.learned = (unsigned char)(now > TAUGHT_LEVEL_MAX ? TAUGHT_LEVEL_MAX : now);
        setTaughtPath(unit, t);
    }
    choosePathMemorized(unit);
}

static int learnLostPathSpells(int unit) {
    UnitAttackRow rows[MONSTER_ATTACK_MAX];
    int count = unitSpellRows(unit, rows), lost = 0;
    const short *known = knownSpellsOf(unit);
    if (count < 0 || countFreeKnownSpells(known) <= 0) return 0;
    for (int i = 0; i < unitTaughtPathCount(unit); i++) {
        TaughtPath t = unitTaughtPaths[unit].list[i];
        int path = taughtPathKeys[t.key].number;
        if (!t.learned || path < 0 || !bestSpellRowLevel(rows, count, path) || countPathSpells(known, UNIT_KNOWN_SPELLS_MAX, path, TAUGHT_LEVEL_MAX)) continue;
        t.learned = 0;
        setTaughtPath(unit, t);
        learnTaughtPathSpells(unit, t.key, 0, bestSpellRowLevel(rows, count, path));
        writeLog("taught_path_spells_learned_again", "unit=%d path=%d", unit, path);
        lost++;
    }
    return lost;
}

static const char *taughtPathProblem(int unit, int key, int level, int *before) {
    int path = key >= 0 && key < taughtPathKeyCount ? taughtPathKeys[key].number : -1;
    if (!afflictionUnitInUse(unit)) return "no_unit";
    if (path < 0 || level < 1 || level > TAUGHT_LEVEL_MAX) return path < 0 ? "unknown_path" : "bad_value";
    if (replayLoadingUnits()) return "in_replay";
    if (!taughtUnitInRange(unit)) return "not_installed";
    UnitAttackRow rows[MONSTER_ATTACK_MAX];
    int count = unitOwnSpellRows(unit, rows);
    if (count < 0) return "no_unit";
    *before = bestSpellRowLevel(rows, count, path);
    if (!*before && countSpellRowPaths(rows, count) >= UNIT_PATHS_MAX) return "too_many_paths";
    if (!*before && count >= MONSTER_ATTACK_MAX) return "no_attack_row";
    return NULL;
}

static const char *teachUnitPath(int unit, int key, int level, const char *from) {
    int before, path = key >= 0 && key < taughtPathKeyCount ? taughtPathKeys[key].number : -1;
    const char *problem = taughtPathProblem(unit, key, level, &before);
    if (problem) return problem;
    TaughtPath *entry = unitTaughtPath(unit, key), t = entry ? *entry : (TaughtPath){.key = (short)key};
    if (before >= level) return NULL;
    if (t.level < level) t.level = (unsigned char)level;
    if (!setTaughtPath(unit, t)) return "too_many_entries";
    if (transformDepth) watchTransformUnit(unit);
    unitsChangeEpoch++;
    writeLog("taught_path_given", "from=%s unit=%d monster=%d path=%d level=%d before=%d learned=%d", from, unit, taughtUnitMonster(unit), path, level, before, t.learned);
    learnTaughtPathSpells(unit, key, before, level);
    noteTaughtPathUnit(unit);
    return NULL;
}

static void learnWaitingWornPaths(int unit);

static int unitOwnsPath(int unit, int key) {
    int path = key >= 0 && key < taughtPathKeyCount ? taughtPathKeys[key].number : -1;
    UnitAttackRow rows[MONSTER_ATTACK_MAX];
    if (path < 0 || !afflictionUnitInUse(unit) || !taughtUnitInRange(unit)) return 0;
    int count = unitOwnSpellRows(unit, rows);
    const TaughtPath *entry = unitTaughtPath(unit, key);
    return (count > 0 && bestSpellRowLevel(rows, count, path) > 0) || (entry && entry->level);
}

static const char *takeOffUnitPath(int unit, int key, const char *from) {
    int path = key >= 0 && key < taughtPathKeyCount ? taughtPathKeys[key].number : -1;
    if (!afflictionUnitInUse(unit)) return "no_unit";
    if (path < 0) return "unknown_path";
    if (replayLoadingUnits()) return "in_replay";
    if (!taughtUnitInRange(unit)) return "not_installed";
    if (!unitOwnsPath(unit, key)) return NULL;
    UnitAttackRow rows[MONSTER_ATTACK_MAX], monsters[MONSTER_ATTACK_MAX];
    int had = bestSpellRowLevel(rows, unitOwnSpellRows(unit, rows), path);
    int monstersOwn = bestSpellRowLevel(monsters, readMonsterAttackRows(monsterRecord(taughtUnitMonster(unit)), monsters), path);
    TaughtPath *entry = unitTaughtPath(unit, key), t = entry ? *entry : (TaughtPath){.key = (short)key};
    t.level = t.kept = 0, t.removed = monstersOwn > 0;
    if (t.learned < had) t.learned = (unsigned char)(had > TAUGHT_LEVEL_MAX ? TAUGHT_LEVEL_MAX : had);
    if (!setTaughtPath(unit, t)) return "too_many_entries";
    if (transformDepth) watchTransformUnit(unit);
    unitsChangeEpoch++;
    writeLog("taught_path_removed", "from=%s unit=%d monster=%d path=%d level=%d monsters_own=%d", from, unit, taughtUnitMonster(unit), path, had, monstersOwn);
    choosePathMemorized(unit);
    learnWaitingWornPaths(unit);
    noteTaughtPathUnit(unit);
    return NULL;
}
