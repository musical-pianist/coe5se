// ---- indestructible: items the game never destroys --------------------------------------------------------------
#pragma once

static unsigned char *keptItems;
static int keptItemsSize;
static int indestructibleState;

static int itemKept(int item) {
    return item >= 0 && item < keptItemsSize && keptItems[item] && !*(const unsigned char *)GAME_PTR(RVA_BATTLE_IS_REPLAY);
}

static int growKeptItems(void) {
    int records = tableRecords(TABLE_ITEM);
    if (keptItemsSize >= records) return 1;
    unsigned char *grown = realloc(keptItems, (size_t)records);
    if (!grown) return 0;
    memset(grown + keptItemsSize, 0, (size_t)(records - keptItemsSize));
    keptItems = grown;
    keptItemsSize = records;
    return 1;
}

static void indestructibleBeforePass(int level) {
    if (level == 2 && keptItems) memset(keptItems, 0, (size_t)keptItemsSize);
}

static void indestructibleCopy(int source, int target) {
    if (target < 0 || !growKeptItems() || target >= keptItemsSize) return;
    keptItems[target] = (unsigned char)itemKept(source);
}

static void indestructibleClear(int item) {
    if (item >= 0 && item < keptItemsSize) keptItems[item] = 0;
}

// ---- The ground ----------------------------------------------------------------------------------------------

static short *groundItemsAt(int x, int y) {
    return (short *)(gameBase + RVA_GROUND_ITEMS) + ((size_t)x * MAP_COLUMN_SQUARES + (size_t)y) * GROUND_ITEMS_PER_SQUARE;
}

static int squareOnMap(int x, int y) {
    return x >= 0 && y >= 0 && x < G32(RVA_MAP_W) && y < G32(RVA_MAP_H) && y < MAP_COLUMN_SQUARES;
}

static int putGroundItem(int x, int y, int item) {
    short *slots = groundItemsAt(x, y);
    for (int i = 0; i < GROUND_ITEMS_PER_SQUARE; i++) {
        if (slots[i] >= 0) continue;
        slots[i] = (short)item;
        if (i + 1 < GROUND_ITEMS_PER_SQUARE) slots[i + 1] = -1;
        return 1;
    }
    return 0;
}

#define INDESTRUCTIBLE_RINGS 40

typedef int (*PlaneAtFn)(int x, int y);
static PlaneAtFn indestructiblePlaneAt;

static int placeKeptItem(int x, int y, int item, const char *why, int *px, int *py) {
    if (!squareOnMap(x, y)) {
        writeLogWarning("indestructible_item_lost", "item=%d x=%d y=%d why=%s reason=no_square", item, x, y, why);
        return 0;
    }
    int plane = indestructiblePlaneAt(x, y);
    for (int r = 0; r <= INDESTRUCTIBLE_RINGS; r++) {
        for (int dx = -r; dx <= r; dx++) {
            for (int dy = -r; dy <= r; dy++) {
                if (dx > -r && dx < r && dy > -r && dy < r) continue;
                int sx = x + dx, sy = y + dy;
                if (!squareOnMap(sx, sy) || (r && indestructiblePlaneAt(sx, sy) != plane)) continue;
                if (!putGroundItem(sx, sy, item)) continue;
                writeLog("indestructible_item_grounded", "item=%d x=%d y=%d why=%s ring=%d", item, sx, sy, why, r);
                *px = sx, *py = sy;
                return 1;
            }
        }
    }
    writeLogWarning("indestructible_item_lost", "item=%d x=%d y=%d why=%s reason=no_room rings=%d", item, x, y, why, INDESTRUCTIBLE_RINGS);
    return 0;
}

static int dropKeptItem(int x, int y, int item, const char *why) {
    int px, py;
    return placeKeptItem(x, y, item, why, &px, &py);
}

static int holdBackClientKeptItem(int unit, int item, int x, int y, const char *why);

#define ITEM_HELD_BY_BATTLE_X (-2)

static int battleAftermath;

static int unitGroundSquare(int unit, int *x, int *y) {
    size_t at = (size_t)unit * UNIT_SIZE;
    int ux = G32(RVA_UNIT_X + at), uy = G32(RVA_UNIT_X + 4 + at);
    if (ux >= 0 && uy >= 0) {
        *x = ux, *y = uy;
        return 1;
    }
    if (ux <= ITEM_HELD_BY_BATTLE_X && (*(const unsigned char *)GAME_PTR(RVA_IN_BATTLE) || battleAftermath)) {
        *x = G32(RVA_BATTLE_X), *y = G32(RVA_BATTLE_Y);
        return 1;
    }
    int lx = (short)G16(RVA_UNIT_LAST_X + at), ly = (short)G16(RVA_UNIT_LAST_X + 2 + at);
    if (ux == ITEM_LOOT_IN_FIGHT_X && squareOnMap(lx, ly)) {
        *x = lx, *y = ly;
        return 1;
    }
    int hx = (short)G16(RVA_UNIT_HOME_X + at), hy = (short)G16(RVA_UNIT_HOME_X + 2 + at);
    if (squareOnMap(hx, hy)) {
        *x = hx, *y = hy;
        return 1;
    }
    return 0;
}

static int isBattleSummon(int unit) {
    return (*(const unsigned long long *)GAME_PTR(RVA_UNITS + (size_t)unit * UNIT_SIZE) & UNIT_STATE_BATTLE_SUMMON) != 0;
}

static int groundUnitKeptItemsAt(int unit, int x, int y, int have, const char *why) {
    if (unit < 0 || unit >= UNIT_TABLE_MAX || isBattleSummon(unit)) return 0;
    int moved = 0;
    for (int p = 0; p < ITEM_POSITION_MAX; p++) {
        int item = unitItemAt(unit, p);
        if (!itemKept(item)) continue;
        if (have < 0) have = unitGroundSquare(unit, &x, &y);
        if (!have) {
            writeLogWarning("indestructible_item_lost", "item=%d unit=%d why=%s reason=no_square", item, unit, why);
            continue;
        }
        if (!holdBackClientKeptItem(unit, item, x, y, why) && !dropKeptItem(x, y, item, why)) continue;
        setUnitItemAt(unit, p, -1);
        moved++;
    }
    if (moved) flushUnitItemCaches(unit);
    return moved;
}

static int groundUnitKeptItems(int unit, const char *why) { return groundUnitKeptItemsAt(unit, -1, -1, -1, why); }

static void keptItemsBefore(int unit, short kept[ITEM_POSITION_MAX]) {
    for (int p = 0; p < ITEM_POSITION_MAX; p++) {
        int item = indestructibleState > 0 && !isBattleSummon(unit) ? unitItemAt(unit, p) : -1;
        kept[p] = (short)(itemKept(item) ? item : -1);
    }
}

static void keptItemsAfter(int unit, const short kept[ITEM_POSITION_MAX]) {
    int x = -1, y = -1, have = -1;
    for (int p = 0; p < ITEM_POSITION_MAX; p++) {
        if (kept[p] < 0 || unitItemAt(unit, p) == kept[p]) continue;
        if (have < 0) have = unitGroundSquare(unit, &x, &y);
        if (have) {
            if (!holdBackClientKeptItem(unit, kept[p], x, y, "no_longer_fits")) dropKeptItem(x, y, kept[p], "no_longer_fits");
        } else writeLogWarning("indestructible_item_lost", "item=%d unit=%d why=no_longer_fits reason=no_square", kept[p], unit);
    }
}

// ---- The catches ---------------------------------------------------------------------------------------------

typedef int (*FoundItemFn)(int x, int y, int item, int kind, int message);
static FoundItemFn gameFoundItemFn;

static __attribute__((unused)) int indestructibleFoundItemHook(int x, int y, int item, int kind, int message) {
    int took = gameFoundItemFn(x, y, item, kind, message);
    if (took <= 0 && itemKept(item)) dropKeptItem(x, y, item, "no_taker");
    return took;
}

static int groundLootKeptItems(int x, int y) {
    int last = G32(RVA_UNIT_COUNT), moved = 0;
    for (int u = 0; u <= last && u < UNIT_TABLE_MAX; u++) {
        size_t at = (size_t)u * UNIT_SIZE;
        int ux = G32(RVA_UNIT_X + at), uy = G32(RVA_UNIT_X + 4 + at), hp = (short)G16(RVA_UNIT_HP + at);
        int dead = ux == x && uy == y && hp <= 0;
        if (dead || ux == ITEM_LOOT_IN_FIGHT_X || (ux <= ITEM_HELD_BY_BATTLE_X && hp <= 0)) moved += groundUnitKeptItems(u, "loot");
    }
    return moved;
}

typedef void (*RebuildArmyFn)(int x, int y);
#ifdef __APPLE__
static void *macRedirectedHook(unsigned int rva);
#endif
static __attribute__((unused)) void lootRebuildHook(int x, int y) {
#ifdef __APPLE__
    RebuildArmyFn recount = (RebuildArmyFn)macRedirectedHook(RVA_REBUILD_SQUARE_ARMY);
    if (recount) recount(x, y);
    else
#endif
        GAME_FN(RebuildArmyFn, RVA_REBUILD_SQUARE_ARMY)(x, y);
    groundLootKeptItems(x, y);
    battleAftermath = 0;
}

static uint64_t (*nextIndestructibleFight)(uint64_t x, uint64_t y);
static __attribute__((unused)) uint64_t indestructibleFightHook(uint64_t x, uint64_t y) {
    battleAftermath = 0;
    uint64_t winner = nextIndestructibleFight(x, y);
    battleAftermath = !*(const unsigned char *)GAME_PTR(RVA_BATTLE_IS_REPLAY);
    return winner;
}

static int indestructiblePromoting;
static uint64_t (*nextIndestructibleRemoveUnit)(uint64_t unit);
static __attribute__((unused)) uint64_t indestructibleRemoveUnitHook(uint64_t unit) {
    if (!indestructiblePromoting) groundUnitKeptItems((int)unit, "removed");
    return nextIndestructibleRemoveUnit(unit);
}

static uint64_t (*nextIndestructibleDamage)(uint64_t unit, uint64_t damage);
static __attribute__((unused)) uint64_t indestructibleDamageHook(uint64_t unit, uint64_t damage) {
    int u = (int)unit, held = u >= 0 && u < UNIT_TABLE_MAX ? G32(RVA_UNIT_X + (size_t)u * UNIT_SIZE) : 0;
    uint64_t result = nextIndestructibleDamage(unit, damage);
    size_t at = (size_t)u * UNIT_SIZE;
    if (held <= ITEM_HELD_BY_BATTLE_X && (short)G16(RVA_UNIT_HP + at) <= 0 && G32(RVA_UNIT_X + at) == -1 &&
        (*(const unsigned char *)GAME_PTR(RVA_IN_BATTLE) || battleAftermath))
        groundUnitKeptItemsAt(u, G32(RVA_BATTLE_X), G32(RVA_BATTLE_Y), 1, "died_held_by_battle");
    return result;
}

static uint64_t (*nextIndestructiblePromote)(uint64_t owner, uint64_t unit, uint64_t monster, uint64_t commander);
static __attribute__((unused)) uint64_t indestructiblePromoteHook(uint64_t owner, uint64_t unit, uint64_t monster, uint64_t commander) {
    indestructiblePromoting++;
    uint64_t result = nextIndestructiblePromote(owner, unit, monster, commander);
    indestructiblePromoting--;
    return result;
}

static void indestructibleNewUnitBefore(const CallInfo *call) {
    int monster = (int)call->args[4];
    if (!keptItemsSize || monster < 0 || monster >= MONSTER_TABLE_MAX || monsterAbility(monster, MONSTER_ABILITY_UNIQUE) <= 0) return;
#ifndef __APPLE__
    int preview = testFieldMonsterPreview.constructing && GetCurrentThreadId() == testFieldMonsterPreview.thread &&
                  monster == testFieldMonsterPreview.monster;
#else
    int preview = 0;
#endif
    if (preview || testFieldAllowsSecondUnique()) return;
#ifndef __APPLE__
    int unit = uniqueGroupUnitFirst(monster);
#else
    int unit = uniqueGroupSearch(monster, -1);
#endif
    if (unit >= 0) groundUnitKeptItems(unit, "unique_remade");
}

static int groundDeadKeptItems(void) {
    int last = G32(RVA_UNIT_COUNT), moved = 0;
    for (int u = 0; u <= last && u < UNIT_TABLE_MAX; u++) {
        size_t at = (size_t)u * UNIT_SIZE;
        if ((short)G16(RVA_UNIT_HP + at) <= 0 && G32(RVA_UNIT_X + at) >= 0) moved += groundUnitKeptItems(u, "dead_at_month");
    }
    return moved;
}
static uint64_t (*nextIndestructibleRecycle)(void);
static __attribute__((unused)) uint64_t indestructibleRecycleHook(void) {
    groundDeadKeptItems();
    return nextIndestructibleRecycle();
}

#ifndef __APPLE__
typedef void (*ClearUnitRecordFn)(int unit);
static void clearRecordHook(int unit) {
    groundUnitKeptItems(unit, "record_cleared");
    GAME_FN(ClearUnitRecordFn, RVA_CLEAR_UNIT_RECORD)(unit);
}
#else
// ---- Mac: the month and the inlined record clears ------------------------------------------------------------
// @platform-split indestructible_clears: Windows redirects the RVA_CLEAR_UNIT_RECORD calls and wraps SITE_RECYCLE_UNITS, Mac step-hooks each inlined clear and the recycling copy's start

static StepHook monthDeadHookMac;
static void monthDeadStepMac(StepContext *ctx, const StepHook *hook) {
    (void)ctx;
    (void)hook;
    groundDeadKeptItems();
}

// @platform-split indestructible_removes: Windows wraps every RVA_REMOVE_UNIT call, Mac also step-hooks the inlined copies that can take a unit with items
static const struct { unsigned int rva; int unitReg; const char *name, *why; } clearStepsMac[] = {
    {RVA_RECYCLE_CLEAR_STEP, 19, "indestructible_recycle", "record_cleared"},
    {RVA_ELIMINATE_CLEAR_STEP, 25, "indestructible_eliminate", "record_cleared"},
    {RVA_OVERPOP_CLEAR_STEP_A, 20, "indestructible_overpop_a", "record_cleared"},
    {RVA_OVERPOP_CLEAR_STEP_B, 20, "indestructible_overpop_b", "record_cleared"},
    {RVA_REMOVE_MONSTERS_STEP, 26, "indestructible_remove_monsters", "removed"},
    {RVA_UNSWALLOW_REMOVE_STEP, 24, "indestructible_unswallow", "removed"},
    {RVA_SHIP_PART_REMOVE_STEP, 0, "indestructible_ship_part", "removed"},
    {RVA_SUNKEN_SHIP_REMOVE_STEP, 19, "indestructible_sunken_ship", "removed"},
    {RVA_UNIMPORTANT_REMOVE_STEP, 26, "indestructible_unimportant", "removed"},
    {RVA_CRUSADER_REMOVE_STEP, 12, "indestructible_crusader", "removed"},
    {RVA_CRUSADE_LEADER_REMOVE_STEP, 11, "indestructible_crusade_leader", "removed"},
};
#define CLEAR_STEPS_MAC (int)(sizeof clearStepsMac / sizeof clearStepsMac[0])
static StepHook clearStepHooksMac[CLEAR_STEPS_MAC];

static void clearRecordStepMac(StepContext *ctx, const StepHook *hook) {
    int i = (int)(hook - clearStepHooksMac);
    groundUnitKeptItems((int)(uint32_t)ctx->x[clearStepsMac[i].unitReg], clearStepsMac[i].why);
}

static int installClearRecordsMac(void) {
    if (!gameCodeMatches) {
        writeLogError("hook_skipped", "site=indestructible_clears reason=game_code_differs");
        return 0;
    }
    monthDeadHookMac.handler = monthDeadStepMac;
    int ok = putStepHookMac(RVA_RECYCLE_UNITS_COUNT_READ, &monthDeadHookMac, "indestructible_month", 0);
    for (int i = 0; i < CLEAR_STEPS_MAC; i++) {
        clearStepHooksMac[i].handler = clearRecordStepMac;
        ok += putStepHookMac(clearStepsMac[i].rva, &clearStepHooksMac[i], clearStepsMac[i].name, 0);
    }
    return ok;
}

static unsigned char *macRedirectedTrampoline(unsigned int rva);

static int redirectLootRebuildMac(void) {
    unsigned char *at = gameBase + RVA_LOOT_REBUILD_ARMY_CALL, *now = blTarget(at);
    unsigned char *recount = macRedirectedTrampoline(RVA_REBUILD_SQUARE_ARMY);
    if (now != gameBase + RVA_REBUILD_SQUARE_ARMY && (!recount || now != recount)) {
        writeLog("hook_skipped", "site=indestructible_loot reason=not_the_expected_call");
        return 0;
    }
    unsigned char *trampoline = newTrampoline((void *)lootRebuildHook);
    uint32_t word = trampoline ? blTo(at, trampoline) : 0;
    if (trampoline && writeGameCode(at, &word, 4)) return 1;
    writeLog("hook_skipped", "site=indestructible_loot reason=%s", trampoline ? "code_unwritable" : "no_padding");
    return 0;
}
#endif

// ---- A LAN client's ground -----------------------------------------------------------------------------------

#define CLIENT_KEPT_MAX 512

enum { CLIENT_KEPT_HELD, CLIENT_KEPT_RECORD_SENT, CLIENT_KEPT_RELEASED };
static struct { short x, y, item; unsigned char state; int unit, turn; } clientKept[CLIENT_KEPT_MAX];
static int clientKeptCount;
static int clientKeptFromAlly;

static void forgetClientKeptItems(void) {
    if (clientKeptCount) writeLog("indestructible_held_items_reset", "count=%d reason=game_loaded", clientKeptCount);
    clientKeptCount = 0;
}

typedef void (*SendSquareFn)(int player, int x, int y);
static SendSquareFn indestructibleSendSquare;
typedef int (*TwoHIncludesFn)(int player, int unit);
static TwoHIncludesFn indestructibleTwoHIncludes;
typedef void (*SendUnitFn)(int player, int unit);
static SendUnitFn indestructibleSendUnit;

static int holdBackClientKeptItem(int unit, int item, int x, int y, const char *why) {
    if (unit < 0 || !isNetworkClient()) return 0;
    if (clientKeptFromAlly) {
        writeLog("indestructible_item_held_back", "item=%d unit=%d x=%d y=%d why=%s by=host", item, unit, x, y, why);
        return 1;
    }
    if (clientKeptCount >= CLIENT_KEPT_MAX) {
        writeLogWarning("indestructible_item_not_held_back", "item=%d unit=%d x=%d y=%d reason=list_full max=%d", item, unit, x, y, CLIENT_KEPT_MAX);
        return 0;
    }
    clientKept[clientKeptCount].x = (short)x, clientKept[clientKeptCount].y = (short)y, clientKept[clientKeptCount].item = (short)item;
    clientKept[clientKeptCount].state = CLIENT_KEPT_HELD, clientKept[clientKeptCount].unit = unit, clientKept[clientKeptCount].turn = G32(RVA_TURN);
    clientKeptCount++;
    writeLog("indestructible_item_held_back", "item=%d unit=%d x=%d y=%d why=%s", item, unit, x, y, why);
    return 1;
}

static int releaseClientKept(int player, int state, int from, int owner, const char *by) {
    int turn = G32(RVA_TURN), released = 0;
    for (int i = from; i < clientKeptCount; i++) {
        if (clientKept[i].state != state || clientKept[i].turn != turn) continue;
        int u = clientKept[i].unit;
        if (owner >= 0 && (short)G16(RVA_UNIT_PLAYER + (size_t)u * UNIT_SIZE) == owner) continue;
        int px, py;
        clientKept[i].state = CLIENT_KEPT_RELEASED;
        if (!placeKeptItem(clientKept[i].x, clientKept[i].y, clientKept[i].item, "held_back", &px, &py)) {
            clientKept[i].unit = -1;
            continue;
        }
        clientKept[i].x = (short)px, clientKept[i].y = (short)py;
        released++;
    }
    int sent = 0;
    for (int i = from; i < clientKeptCount && released; i++) {
        if (clientKept[i].state != CLIENT_KEPT_RELEASED || clientKept[i].unit < 0) continue;
        int x = clientKept[i].x, y = clientKept[i].y;
        for (int j = i; j < clientKeptCount; j++)
            if (clientKept[j].state == CLIENT_KEPT_RELEASED && clientKept[j].x == x && clientKept[j].y == y) clientKept[j].unit = -1;
        indestructibleSendSquare(player, x, y);
        sent++;
        writeLog("indestructible_square_sent", "player=%d x=%d y=%d by=%s", player, x, y, by);
    }
    int n = 0;
    for (int i = 0; i < clientKeptCount; i++)
        if (clientKept[i].state != CLIENT_KEPT_RELEASED) clientKept[n++] = clientKept[i];
    clientKeptCount = n;
    return sent;
}

static uint64_t (*gamePutFullUnitFn)(uint64_t unit);
static __attribute__((unused)) uint64_t indestructiblePutFullUnitHook(uint64_t unit) {
    if (isNetworkClient())
        for (int i = 0; i < clientKeptCount; i++)
            if (clientKept[i].unit == (int)unit && clientKept[i].state == CLIENT_KEPT_HELD) clientKept[i].state = CLIENT_KEPT_RECORD_SENT;
    return gamePutFullUnitFn(unit);
}

static uint64_t (*gameSendUnitFn)(uint64_t player, uint64_t unit);
static __attribute__((unused)) uint64_t indestructibleSendUnitHook(uint64_t player, uint64_t unit) {
    uint64_t result = gameSendUnitFn(player, unit);
    if (isNetworkClient()) releaseClientKept((int)(short)player, CLIENT_KEPT_RECORD_SENT, 0, -1, "record");
    return result;
}

static uint64_t (*gameSendUnitsFn)(uint64_t player, uint64_t count, uint64_t units);
static __attribute__((unused)) uint64_t indestructibleSendUnitsHook(uint64_t player, uint64_t count, uint64_t units) {
    uint64_t result = gameSendUnitsFn(player, count, units);
    if (isNetworkClient()) releaseClientKept((int)(short)player, CLIENT_KEPT_RECORD_SENT, 0, -1, "record");
    return result;
}

static int unitHasKeptItems(int unit) {
    for (int p = 0; p < ITEM_POSITION_MAX; p++)
        if (itemKept(unitItemAt(unit, p))) return 1;
    for (int i = 0; i < clientKeptCount; i++)
        if (clientKept[i].unit == unit && clientKept[i].state != CLIENT_KEPT_RELEASED) return 1;
    return 0;
}

static uint64_t (*gameSendKillUnitFn)(uint64_t player, uint64_t unit);
static __attribute__((unused)) uint64_t indestructibleSendKillUnitHook(uint64_t player, uint64_t unit) {
    int u = (int)unit, p = (int)(short)player;
    if (isNetworkClient() && u >= 0 && u < UNIT_TABLE_MAX && (short)G16(RVA_UNIT_PLAYER + (size_t)u * UNIT_SIZE) == p && unitHasKeptItems(u)) {
        groundUnitKeptItems(u, "killed");
        indestructibleSendUnit(p, u);
    }
    return gameSendKillUnitFn(player, unit);
}

static uint64_t (*gameItemTransferFn)(uint64_t unit, uint64_t position, uint64_t inFight);
static __attribute__((unused)) uint64_t indestructibleItemTransferHook(uint64_t unit, uint64_t position, uint64_t inFight) {
    int from = clientKeptCount, u = (int)unit;
    uint64_t result = gameItemTransferFn(unit, position, inFight);
    if (isNetworkClient() && u >= 0 && u < UNIT_TABLE_MAX && clientKeptCount > from) {
        int owner = (short)G16(RVA_UNIT_PLAYER + (size_t)u * UNIT_SIZE);
        releaseClientKept(owner, CLIENT_KEPT_HELD, from, owner, "ally_give");
    }
    return result;
}

static uint64_t (*gameRecvAllyItemFn)(void);
static __attribute__((unused)) uint64_t indestructibleRecvAllyItemHook(void) {
    clientKeptFromAlly++;
    uint64_t result = gameRecvAllyItemFn();
    clientKeptFromAlly--;
    return result;
}

static int releaseClientKeptAt2h(int player) {
    int turn = G32(RVA_TURN);
    for (int i = 0; i < clientKeptCount; i++) {
        if (clientKept[i].state == CLIENT_KEPT_RELEASED) continue;
        if (clientKept[i].turn == turn && (clientKept[i].state == CLIENT_KEPT_RECORD_SENT || indestructibleTwoHIncludes(player, clientKept[i].unit) > 0)) {
            clientKept[i].state = CLIENT_KEPT_RECORD_SENT;
            continue;
        }
        writeLog("indestructible_item_not_grounded", "item=%d unit=%d x=%d y=%d reason=host_keeps_holder", clientKept[i].item, clientKept[i].unit, clientKept[i].x, clientKept[i].y);
        clientKept[i].state = CLIENT_KEPT_RELEASED, clientKept[i].unit = -1;
    }
    int sent = releaseClientKept(player, CLIENT_KEPT_RECORD_SENT, 0, -1, "2h");
    clientKeptCount = 0;
    return sent;
}

static uint64_t (*gameSavePlayer2hFn)(uint64_t player, uint64_t path);
static __attribute__((unused)) uint64_t indestructibleSave2hHook(uint64_t player, uint64_t path) {
    if (isNetworkClient()) releaseClientKeptAt2h((int)player);
    return gameSavePlayer2hFn(player, path);
}

#ifdef __APPLE__
// ---- Mac: the client's 2h --------------------------------------------------------------------------------------

static StepHook save2hHookMac;
static void save2hStepMac(StepContext *ctx, const StepHook *hook) {
    (void)hook;
    if (isNetworkClient()) releaseClientKeptAt2h((int)(int32_t)ctx->x[20]);
}

static int installSave2hMac(void) {
    if (!gameCodeMatches) {
        writeLogError("hook_skipped", "site=indestructible_save_2h reason=game_code_differs");
        return 0;
    }
    save2hHookMac.handler = save2hStepMac;
    return putStepHookMac(RVA_SAVE_2H_PLAYER_CHECK, &save2hHookMac, "indestructible_save_2h", 0);
}
#endif

// ---- The square's info window --------------------------------------------------------------------------------

static int groundInfoX = -1, groundInfoY = -1;
static uint64_t (*nextGroundInfoScreen)(int player, int x, int y, int mode);
static __attribute__((unused)) uint64_t groundInfoScreen(int player, int x, int y, int mode) {
    groundInfoX = x, groundInfoY = y;
    uint64_t result = nextGroundInfoScreen(player, x, y, mode);
    groundInfoX = groundInfoY = -1;
    return result;
}

static uint64_t (*nextGroundInfoRow)(short style);
static __attribute__((unused)) uint64_t groundInfoRow(short style) {
    if (squareOnMap(groundInfoX, groundInfoY)) {
        const short *slots = groundItemsAt(groundInfoX, groundInfoY);
        for (int i = 0; i < GROUND_ITEMS_PER_SQUARE && slots[i] >= 0; i++) {
            if (slots[i] >= tableRecords(TABLE_ITEM)) break;
            if (i == 0) textButtonAsIs(0, "Magic item(s) here:");
            textButtonAsIs(0, (const char *)(tableAddress(TABLE_ITEM) + (size_t)slots[i] * ITEM_SIZE));
        }
    }
    return nextGroundInfoRow(style);
}

// ---- Installing ----------------------------------------------------------------------------------------------

static int indestructiblePlaneAtGame(int x, int y) { return GAME_FN(PlaneAtFn, RVA_PLANE_AT)(x, y); }

// @platform-split indestructible: Mac step-hooks its inlined record clears and 2h save, mirrors RVA_2H_UNIT_INCLUDED, and runs the factions' recount in the loot's redirect
static int installIndestructible(void) {
    if (indestructibleState) return indestructibleState > 0;
    if (!indestructiblePlaneAt) indestructiblePlaneAt = indestructiblePlaneAtGame;
    char owner[64];
    moduleFileName((void *)groundInfoRow, owner, sizeof owner);
    void *found = gameBase + RVA_FOUND_ITEM;
    int entries = fanpatchHookCreate(found, (void *)indestructibleFoundItemHook, (void **)&gameFoundItemFn) && fanpatchHookEnable(found, 1);
    entries += installEnforceItemsHook();
    indestructibleSendSquare = GAME_FN(SendSquareFn, RVA_NET_SEND_SQUARE);
#ifndef __APPLE__
    indestructibleTwoHIncludes = GAME_FN(TwoHIncludesFn, RVA_2H_UNIT_INCLUDED);
#else
    indestructibleTwoHIncludes = turnFileCarriesUnit;
#endif
    indestructibleSendUnit = GAME_FN(SendUnitFn, RVA_NET_SEND_UNIT);
    static const struct { unsigned int rva; void *hook; void **game; } lan[] = {
        {RVA_NET_PUT_FULL_UNIT, (void *)indestructiblePutFullUnitHook, (void **)&gamePutFullUnitFn},
#ifndef __APPLE__
        {RVA_SAVE_PLAYER_2H, (void *)indestructibleSave2hHook, (void **)&gameSavePlayer2hFn},
#endif
        {RVA_NET_SEND_UNIT, (void *)indestructibleSendUnitHook, (void **)&gameSendUnitFn},
        {RVA_NET_SEND_UNITS, (void *)indestructibleSendUnitsHook, (void **)&gameSendUnitsFn},
        {RVA_NET_SEND_KILL_UNIT, (void *)indestructibleSendKillUnitHook, (void **)&gameSendKillUnitFn},
        {RVA_ITEM_TRANSFER, (void *)indestructibleItemTransferHook, (void **)&gameItemTransferFn},
        {RVA_NET_RECV_ALLY_ITEM, (void *)indestructibleRecvAllyItemHook, (void **)&gameRecvAllyItemFn},
    };
    int lanCount = (int)(sizeof lan / sizeof lan[0]);
    for (int i = 0; i < lanCount; i++) {
        void *target = gameBase + lan[i].rva;
        entries += fanpatchHookCreate(target, lan[i].hook, lan[i].game) && fanpatchHookEnable(target, 1);
    }
    int sites = wrapSite(SITE_REMOVE_UNIT, (void *)indestructibleRemoveUnitHook, (void **)&nextIndestructibleRemoveUnit) +
                wrapSite(SITE_PROMOTE_UNIT, (void *)indestructiblePromoteHook, (void **)&nextIndestructiblePromote) +
                wrapSite(SITE_BATTLE_RESOLVE, (void *)indestructibleFightHook, (void **)&nextIndestructibleFight) +
                wrapSite(SITE_DAMAGE_UNIT, (void *)indestructibleDamageHook, (void **)&nextIndestructibleDamage) +
#ifndef __APPLE__
                wrapSite(SITE_RECYCLE_UNITS, (void *)indestructibleRecycleHook, (void **)&nextIndestructibleRecycle) +
#endif
                apiObserve(SITE_NEW_UNIT, indestructibleNewUnitBefore, NULL) +
                wrapSite(SITE_SQUARE_INFO_SCREEN, (void *)groundInfoScreen, (void **)&nextGroundInfoScreen) +
                wrapSite(SITE_SQUARE_INFO_BUTTON_ROW, (void *)groundInfoRow, (void **)&nextGroundInfoRow);
    int siteCount = 8;
#ifndef __APPLE__
    static const struct { unsigned int rva, target; const char *label; } calls[] = {
        {RVA_LOOT_REBUILD_ARMY_CALL, RVA_REBUILD_SQUARE_ARMY, "indestructible_loot"},
        {RVA_RECYCLE_CLEAR_RECORD_CALL, RVA_CLEAR_UNIT_RECORD, "indestructible_recycle"},
        {RVA_ELIMINATE_CLEAR_RECORD_A, RVA_CLEAR_UNIT_RECORD, "indestructible_eliminate_a"},
        {RVA_ELIMINATE_CLEAR_RECORD_B, RVA_CLEAR_UNIT_RECORD, "indestructible_eliminate_b"},
        {RVA_OVERPOP_CLEAR_RECORD_A, RVA_CLEAR_UNIT_RECORD, "indestructible_overpop_a"},
        {RVA_OVERPOP_CLEAR_RECORD_B, RVA_CLEAR_UNIT_RECORD, "indestructible_overpop_b"},
    };
    int redirects = 0, callCount = (int)(sizeof calls / sizeof calls[0]);
    for (int i = 0; i < callCount; i++)
        redirects += redirectBattleCall(calls[i].rva, calls[i].target, i ? (void *)clearRecordHook : (void *)lootRebuildHook, calls[i].label);
#else
    int redirects = redirectLootRebuildMac() + installClearRecordsMac() + installSave2hMac();
    int callCount = 1 + 1 + CLEAR_STEPS_MAC + 1;
    siteCount--;
#endif
    int ok = entries + sites + redirects, parts = 2 + lanCount + siteCount + callCount;
    indestructibleState = ok == parts ? 1 : -1;
    writeInstallLogFields("indestructible_installed", ok, parts, "entries=%d sites=%d calls=%d owner=%s", entries, sites, redirects, owner);
    return indestructibleState > 0;
}

static int indestructibleLine(int item, int on, int mod) {
    if (!growKeptItems()) {
        refuseC5mLine("indestructible", spellModName(mod), "out_of_memory", "line=%d", G32(RVA_MOD_LINE));
        return 1;
    }
    keptItems[item] = (unsigned char)(on != 0);
    if (on) installIndestructible();
    writeLog("item_word_added", "word=indestructible value=%d item=%d mod=%d", on != 0, item, mod);
    return 1;
}
