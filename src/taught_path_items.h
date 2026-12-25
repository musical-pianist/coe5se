#pragma once

#define ITEM_TAUGHT_PATHS_MAX UNIT_PATHS_MAX

typedef struct {
    int count;
    struct { short key; unsigned char level, worn; } paths[ITEM_TAUGHT_PATHS_MAX];
} ItemTaughtPaths;

static ItemTaughtPaths *itemTaughtPaths;
static int itemTaughtPathsSize;
static int wornPathItemCount;

static const ItemTaughtPaths *itemTaughtPathsOf(int item) {
    if (item < 0 || item >= itemTaughtPathsSize || !itemTaughtPaths[item].count) return NULL;
    return &itemTaughtPaths[item];
}

static int itemPathsWorn(const ItemTaughtPaths *t) {
    int worn = 0;
    for (int i = 0; t && i < t->count; i++) worn += t->paths[i].worn;
    return worn;
}

static int storeItemTaughtPaths(int item, const ItemTaughtPaths *t) {
    int records = tableRecords(TABLE_ITEM);
    if (item < 0 || item >= records) return 0;
    if (item >= itemTaughtPathsSize) {
        if (!t->count) return 1;
        ItemTaughtPaths *grown = realloc(itemTaughtPaths, (size_t)records * sizeof *grown);
        if (!grown) return 0;
        memset(grown + itemTaughtPathsSize, 0, (size_t)(records - itemTaughtPathsSize) * sizeof *grown);
        itemTaughtPaths = grown;
        itemTaughtPathsSize = records;
    }
    wornPathItemCount += (itemPathsWorn(t) > 0) - (itemPathsWorn(&itemTaughtPaths[item]) > 0);
    itemTaughtPaths[item] = *t;
    return 1;
}

static const char *addItemTaughtPath(int item, int key, int level, int worn) {
    const ItemTaughtPaths *has = itemTaughtPathsOf(item);
    ItemTaughtPaths t = has ? *has : (ItemTaughtPaths){0};
    int at = 0;
    while (at < t.count && t.paths[at].key != key) at++;
    if (at == ITEM_TAUGHT_PATHS_MAX) return "too_many_paths";
    t.paths[at].key = (short)key, t.paths[at].level = (unsigned char)level, t.paths[at].worn = (unsigned char)worn;
    if (at == t.count) t.count++;
    return storeItemTaughtPaths(item, &t) ? NULL : "out_of_memory";
}

static void itemTaughtPathsBeforePass(int level) {
    if (level != 2 || !itemTaughtPaths) return;
    memset(itemTaughtPaths, 0, (size_t)itemTaughtPathsSize * sizeof *itemTaughtPaths);
    wornPathItemCount = 0;
}

static void itemTaughtPathsCopy(int source, int target) {
    const ItemTaughtPaths *has = itemTaughtPathsOf(source);
    ItemTaughtPaths t = has ? *has : (ItemTaughtPaths){0};
    if (!storeItemTaughtPaths(target, &t)) writeLogError("item_taught_paths_dropped", "reason=out_of_memory item=%d from=%d", target, source);
}
static void itemTaughtPathsClear(int item) { storeItemTaughtPaths(item, &(ItemTaughtPaths){0}); }

// ---- While worn ---------------------------------------------------------------------------------
static int unitWearsPath(int unit) {
    if (!wornPathItemCount || unit < 0 || unit >= UNIT_TABLE_MAX) return 0;
    int last = unitExtraItemCount(unit) ? ITEM_POSITION_MAX : UNIT_ITEM_SLOTS;
    for (int p = 0; p < last; p++)
        if (itemPathsWorn(itemTaughtPathsOf(unitItemAt(unit, p)))) return 1;
    return 0;
}

static int wornItemAt(int unit, int position, int without) { return position == without ? -1 : unitItemAt(unit, position); }

static int itemsTakePathOff(int unit, int path, int without) {
    for (int p = 0; p < ITEM_POSITION_MAX; p++) {
        const ItemTaughtPaths *t = itemTaughtPathsOf(wornItemAt(unit, p, without));
        for (int i = 0; t && i < t->count; i++)
            if (t->paths[i].worn && !t->paths[i].level && taughtPathKeys[t->paths[i].key].number == path) return 1;
    }
    return 0;
}

static void addItemPathsToRows(int unit, UnitAttackRow rows[MONSTER_ATTACK_MAX], int *count, int without) {
    if (!unitWearsPath(unit)) return;
    int kept = 0;
    for (int r = 0; r < *count; r++)
        if (!isSpellAttackType(rows[r].type) || !itemsTakePathOff(unit, rows[r].weapon, without)) rows[kept++] = rows[r];
    *count = kept;
    for (int p = 0; p < ITEM_POSITION_MAX; p++) {
        const ItemTaughtPaths *t = itemTaughtPathsOf(wornItemAt(unit, p, without));
        for (int i = 0; t && i < t->count; i++) {
            int path = taughtPathKeys[t->paths[i].key].number;
            if (t->paths[i].worn && t->paths[i].level && path >= 0 && !itemsTakePathOff(unit, path, without)) addSpellPathToRows(rows, count, path, t->paths[i].level, UNIT_PATHS_MAX);
        }
    }
}

static void addWornPathsToRows(int unit, UnitAttackRow rows[MONSTER_ATTACK_MAX], int *count) { addItemPathsToRows(unit, rows, count, -1); }

static int teachesWornPathsHere(int unit) {
    if (replayLoadingUnits() || *(const unsigned char *)GAME_PTR(RVA_IN_BATTLE)) return 0;
    if (netRoleNow() != NET_ROLE_CLIENT) return 1;
    return netClientInTurn && (short)G16(RVA_UNIT_PLAYER + (size_t)unit * UNIT_SIZE) == G32(RVA_ACTIVE_PLAYER);
}

static int noteWornPaths(int unit, int teach) {
    UnitAttackRow own[MONSTER_ATTACK_MAX], all[MONSTER_ATTACK_MAX];
    int ownCount = unitOwnSpellRows(unit, own), allCount = unitSpellRows(unit, all), changed = 0;
    if (ownCount < 0 || allCount < 0 || !taughtUnitInRange(unit)) return 0;
    for (int p = 0; p < ITEM_POSITION_MAX; p++) {
        const ItemTaughtPaths *t = itemTaughtPathsOf(unitItemAt(unit, p));
        for (int i = 0; t && i < t->count; i++) {
            int key = t->paths[i].key, path = taughtPathKeys[key].number;
            if (!t->paths[i].worn || path < 0) continue;
            int before = bestSpellRowLevel(own, ownCount, path), now = bestSpellRowLevel(all, allCount, path);
            TaughtPath *entry = unitTaughtPath(unit, key), e = entry ? *entry : (TaughtPath){.key = (short)key};
            if (now <= before || now <= e.learned) continue;
            if (teach) {
                writeLog("worn_path_learned", "unit=%d item=%d position=%d path=%d level=%d before=%d learned=%d", unit, unitItemAt(unit, p), p,
                         path, now, before, e.learned);
                learnTaughtPathSpells(unit, key, before, now);
            } else {
                e.learned = (unsigned char)now;
                setTaughtPath(unit, e);
            }
            changed++;
        }
    }
    if (changed) unitsChangeEpoch++, noteTaughtPathUnit(unit);
    return changed;
}

static int unitPathUnmemorized(int unit, int path) {
    int level = taughtPathLevel(unit, path);
    return level > 0 && countPathSpells(knownSpellsOf(unit), UNIT_KNOWN_SPELLS_MAX, path, level) &&
           !countPathSpells(memorizedSpellsOf(unit), UNIT_MEMORIZED_SPELLS_MAX, path, level);
}

static int wornPathUnmemorized(int unit) {
    for (int p = 0; p < ITEM_POSITION_MAX; p++) {
        const ItemTaughtPaths *t = itemTaughtPathsOf(unitItemAt(unit, p));
        for (int i = 0; t && i < t->count; i++) {
            int path = taughtPathKeys[t->paths[i].key].number;
            if (t->paths[i].worn && path >= 0 && unitPathUnmemorized(unit, path)) return 1;
        }
    }
    return 0;
}

static void learnWaitingWornPaths(int unit) {
    if (!unitWearsPath(unit) || !teachesWornPathsHere(unit)) return;
    if (!noteWornPaths(unit, 1) && wornPathUnmemorized(unit)) choosePathMemorized(unit);
}

static struct GoneItem { int unit, item; } *itemsGoneInFight;
static int goneItemCount, goneItemCapacity;
static void forgetItemsGoneInFight(void) { goneItemCount = 0; }

static void learnPathsItemGone(int unit, int item) {
    learnWaitingWornPaths(unit);
    const ItemTaughtPaths *t = itemTaughtPathsOf(item);
    if (!itemPathsWorn(t)) return;
    if (*(const unsigned char *)GAME_PTR(RVA_IN_BATTLE)) {
        if (growList((void **)&itemsGoneInFight, &goneItemCapacity, goneItemCount + 1, sizeof itemsGoneInFight[0])) itemsGoneInFight[goneItemCount++] = (struct GoneItem){unit, item};
        else writeLogError("worn_path_not_memorized", "reason=out_of_memory unit=%d item=%d", unit, item);
        return;
    }
    if (!teachesWornPathsHere(unit)) return;
    for (int i = 0; i < t->count; i++) {
        int path = taughtPathKeys[t->paths[i].key].number;
        if (!t->paths[i].worn || t->paths[i].level || path < 0 || !unitPathUnmemorized(unit, path)) continue;
        choosePathMemorized(unit);
        return;
    }
}

static int countItemsGoneInFight(void) { return goneItemCount; }
static void moveItemsGoneInFight(int from, int to, int first) {
    for (int i = first; i < goneItemCount; i++)
        if (itemsGoneInFight[i].unit == from) itemsGoneInFight[i].unit = to;
}

static void settleItemsGoneInFight(void) {
    if (!goneItemCount || *(const unsigned char *)GAME_PTR(RVA_IN_BATTLE)) return;
    for (int i = 0; i < goneItemCount; i++)
        if (afflictionUnitInUse(itemsGoneInFight[i].unit)) learnPathsItemGone(itemsGoneInFight[i].unit, itemsGoneInFight[i].item);
    goneItemCount = 0;
}

typedef uint64_t (*ItemTransferFn)(uint64_t unit, uint64_t position, uint64_t inFight);
static uint64_t gameItemTransfer(uint64_t unit, uint64_t position, uint64_t inFight) { return GAME_FN(ItemTransferFn, RVA_ITEM_TRANSFER)(unit, position, inFight); }
static ItemTransferFn transferItem = gameItemTransfer;
static uint64_t cardItemTransferHook(uint64_t unit, uint64_t position, uint64_t inFight) {
    int item = position < ITEM_POSITION_MAX ? unitItemAt((int)unit, (int)position) : -1;
    uint64_t result = transferItem(unit, position, inFight);
    if (item >= 0 && unitItemAt((int)unit, (int)position) != item) learnPathsItemGone((int)unit, item);
    return result;
}

static void learnWornItem(int unit, int item) {
    if (!itemPathsWorn(itemTaughtPathsOf(item))) {
        learnWaitingWornPaths(unit);
        return;
    }
    if (!unitWearsPath(unit) || !teachesWornPathsHere(unit)) return;
    if (!noteWornPaths(unit, 1)) choosePathMemorized(unit);
}

static const char *itemShownName(int item) { return (const char *)tableAddress(TABLE_ITEM) + (size_t)item * ITEM_SIZE; }

typedef struct { short key, position; } WaitingPath;
#define WAITING_PATHS_MAX (ITEM_POSITION_MAX * ITEM_TAUGHT_PATHS_MAX)

static int listWaitingPaths(int unit, int without, WaitingPath waiting[WAITING_PATHS_MAX]) {
    UnitAttackRow rows[MONSTER_ATTACK_MAX];
    int count = unitWearsPath(unit) ? unitOwnSpellRows(unit, rows) : -1, n = 0;
    if (count < 0) return 0;
    addItemPathsToRows(unit, rows, &count, without);
    for (int p = 0; p < ITEM_POSITION_MAX; p++) {
        const ItemTaughtPaths *t = itemTaughtPathsOf(wornItemAt(unit, p, without));
        for (int i = 0; t && i < t->count; i++) {
            int path = taughtPathKeys[t->paths[i].key].number;
            if (t->paths[i].worn && t->paths[i].level && path >= 0 && !bestSpellRowLevel(rows, count, path) && !itemsTakePathOff(unit, path, without))
                waiting[n++] = (WaitingPath){t->paths[i].key, (short)p};
        }
    }
    return n;
}

static void noticeStoppedPaths(int unit, const WaitingPath *before, int count, int given, int inEvent) {
    WaitingPath now[WAITING_PATHS_MAX];
    int n = listWaitingPaths(unit, -1, now);
    for (int i = 0; i < n; i++) {
        int told = 0, item = unitItemAt(unit, now[i].position);
        for (int b = 0; b < count && now[i].position != given; b++) told |= before[b].key == now[i].key && before[b].position == now[i].position;
        if (told) continue;
        writeLog("worn_path_waits", "unit=%d item=%d path=%d", unit, item, taughtPathKeys[now[i].key].number);
        noticeFullPaths(unit, now[i].key, itemShownName(item), inEvent);
    }
}

static void noticeWaitingWornPaths(int unit, int item, int position) {
    if (!itemPathsWorn(itemTaughtPathsOf(item)) || !teachesWornPathsHere(unit)) return;
    WaitingPath before[WAITING_PATHS_MAX];
    noticeStoppedPaths(unit, before, listWaitingPaths(unit, position, before), position, 0);
}

static const char *changeUnitPath(int unit, int key, int level, const char *from) {
    if (!level) return takeOffUnitPath(unit, key, from);
    WaitingPath before[WAITING_PATHS_MAX];
    int count = listWaitingPaths(unit, -1, before);
    const char *reason = teachUnitPath(unit, key, level, from);
    if (!reason) noticeStoppedPaths(unit, before, count, -1, !strcmp(from, "event"));
    return reason;
}

static void noteWornStartItems(int unit) {
    if (unitWearsPath(unit)) noteWornPaths(unit, 0);
}

static void learnPathsEachMonth(const CallInfo *call) {
    (void)call;
    forgetUpgradedUnit();
    settleItemsGoneInFight();
    for (int i = taughtPathHolderCount - 1; i >= 0; i--)
        if (afflictionUnitInUse(taughtPathHolders[i]) && learnLostPathSpells(taughtPathHolders[i])) unitsChangeEpoch++;
    if (!wornPathItemCount) return;
    int last = G32(RVA_UNIT_COUNT);
    for (int u = 0; u <= last && u < UNIT_TABLE_MAX; u++)
        if (unitWearsPath(u) && afflictionUnitInUse(u)) learnWaitingWornPaths(u);
}

// ---- On use -------------------------------------------------------------------------------------
static void refuseTaughtPath(const char *reason, const char *from, const char *source, int unit, int key, int level) {
    writeLogWarning("taught_path_refused", "reason=%s from=%s unit=%d path=%.32s level=%d", reason, from, unit, taughtPathKeys[key].name, level);
    if (!strcmp(reason, "too_many_paths")) noticeFullPaths(unit, key, source, source == EVENT_SOURCE);
}

static void teachUsedItem(int unit, int item) {
    const ItemTaughtPaths *t = itemTaughtPathsOf(item);
    if (!t || itemPathsWorn(t) == t->count || item < 1) return;
    for (int teach = 0; teach < 2; teach++)
        for (int i = 0; i < t->count; i++) {
            if (t->paths[i].worn || (t->paths[i].level > 0) != teach) continue;
            const char *reason = changeUnitPath(unit, t->paths[i].key, t->paths[i].level, "item");
            if (reason) refuseTaughtPath(reason, "item", itemShownName(item), unit, t->paths[i].key, t->paths[i].level);
        }
}

static void learnItemTurnedInto(int unit, int item, int position) {
    int now = wornPathItemCount ? unitItemAt(unit, position) : item;
    if (now == item) return;
    learnPathsItemGone(unit, item);
    if (!itemPathsWorn(itemTaughtPathsOf(now))) return;
    learnWornItem(unit, now);
    noticeWaitingWornPaths(unit, now, position);
}

static void noticeUselessItem(int unit, int item) {
    const ItemTaughtPaths *t = itemTaughtPathsOf(item);
    for (int i = 0; t && i < t->count; i++) {
        int before = 0;
        const char *problem = t->paths[i].worn || !t->paths[i].level ? NULL : taughtPathProblem(unit, t->paths[i].key, t->paths[i].level, &before);
        if (problem && !strcmp(problem, "too_many_paths")) refuseTaughtPath(problem, "item", itemShownName(item), unit, t->paths[i].key, t->paths[i].level);
    }
}

static int rateItemPathUse(int unit, int item, int rating) {
    const ItemTaughtPaths *t = itemTaughtPathsOf(item);
    if (rating || !t || item < 1 || (itemFirstAbility(item, ITEM_ABILITY_USEABLE) < 1 && itemFirstAbility(item, ITEM_ABILITY_CONSUMABLE) < 1)) return rating;
    int takes = 0;
    for (int i = 0; i < t->count; i++) takes += !t->paths[i].worn && !t->paths[i].level && unitOwnsPath(unit, t->paths[i].key);
    for (int i = 0; i < t->count; i++) {
        int before = 0;
        if (t->paths[i].worn || !t->paths[i].level) continue;
        const char *problem = taughtPathProblem(unit, t->paths[i].key, t->paths[i].level, &before);
        if (problem ? takes && !strcmp(problem, "too_many_paths") : before < t->paths[i].level) return 2;
    }
    return takes > 0;
}

static int mapItemRatingHook(int unit, int item) {
    int rating = GAME_FN(int (*)(int, int), RVA_AI_ITEM_USE_RATING)(unit, item);
    if (rating < 1) noticeUselessItem(unit, item);
    return rating;
}

// ---- The item card ------------------------------------------------------------------------------
#define PATH_CARD_ICON 0

static unsigned itemPathCardLines(int item) {
    const ItemTaughtPaths *t = itemTaughtPathsOf(item);
    unsigned printed = 0;
    for (int i = 0; t && i < t->count; i++) {
        int path = taughtPathKeys[t->paths[i].key].number;
        if (path < 0) continue;
        char label[TRAIT_LINE_LABEL_MAX + 1];
        if (t->paths[i].level) snprintf(label, sizeof label, t->paths[i].worn ? "%.40s level %d" : "Grants %.40s level %d on use", spellPathNames()[path], t->paths[i].level);
        else snprintf(label, sizeof label, t->paths[i].worn ? "Removes %.40s" : "Removes %.40s on use", spellPathNames()[path]);
        printed += GAME_FN(AbilityLineFn, RVA_ABILITY_LIST)(PATH_CARD_ICON, "%s", label) > 0;
    }
    return printed;
}
