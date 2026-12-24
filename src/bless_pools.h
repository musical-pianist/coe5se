#pragma once

#define BLESS_POOLS_MAX        200
#define BLESS_GAME_POOLS       2
#define BLESS_POOL_SLOTS       (BLESS_GAME_POOLS + BLESS_POOLS_MAX)
#define BLESS_POOL_LINES_MAX   200
#define BLESS_CHANCE_MAX       1000
#define BLESS_POOL_NAME_SIZE   64
#define BLESS_DRAW_TRIES       999
#define BLESS_KIND_FIRST       0x10000
#define BLESS_KIND_STEP        102
#define BLESS_KIND_NO_ROLL     101
#define BLESS_POOLS_VERSION    1
#define BLESS_GAIN_LINES_MAX   10000
#define BLESS_PLAYERS          PLAYER_SLOTS_MOVED
#define BLESS_DESCR_SIZE       (TRAIT_LINE_TEXT_MAX + 1)
#define BLESS_POOL_TATTOO      (-2)
#define BLESS_MARKS_MAX        BLESS_POOL_SLOTS
#define BLESS_ITEM_MARKS_AT    (MONSTER_TABLE_MAX + MOD_MONSTERS_ADDED)
#define BLESS_MARK_HOLDERS     (BLESS_ITEM_MARKS_AT + ITEM_TABLE_MAX + MOD_ITEMS_ADDED)
#define BLESS_UNIT_MARKS_MAX   BLESS_POOL_SLOTS
#define BLESS_MARK_LINES_MAX   40000
#define BLESS_START_ID         0x28
#define BLESS_CLASS_LINES_MAX  40000

typedef struct { char name[BLESS_POOL_NAME_SIZE], descr[BLESS_DESCR_SIZE]; int icon, picture; } BlessLook;
static void resetBlessLook(BlessLook *l) { l->name[0] = l->descr[0] = '\0', l->icon = l->picture = -1; }

typedef struct { short effect, chance; int amount, cap; unsigned char game; } BlessLine;

typedef struct {
    char name[BLESS_POOL_NAME_SIZE];
    char mod[64];
    int declared;
    int typed;
    int touched;
    int lineCount;
    BlessLine lines[BLESS_POOL_LINES_MAX];
    BlessLook look;
    int marked;
    char changer[64];
} BlessPool;
#define BLESS_CHANGERS "several_mods"

static BlessPool *blessPools;
static BlessLook blessTattooLook = {"", "", -1, -1};
#define BLESS_TATTOO_NAME "Magic Tattoo"
static int blessPoolCount;

enum { BLESS_CLASS_ADD, BLESS_CLASS_REMOVE, BLESS_CLASS_CLEAR, BLESS_CLASS_COPY };
typedef struct { int kind, source, fileLine; BlessLine line; char mod[64]; } BlessClassChange;

typedef struct {
    short cls, pool;
    BlessLook look;
    BlessClassChange *changes;
    int changeCount, changeCapacity;
    BlessLine *lines;
    int lineCount, listed;
} BlessClassPool;
static BlessClassPool *blessClassPools;
static int blessClassPoolCount, blessClassPoolCapacity, blessClassChangeCount;

typedef struct { short player, pool, effect; int amount; } BlessEntry;
static BlessEntry *blessEntries;
static int blessEntryCount, blessEntryCapacity;
static int (*blessSums)[BLESS_EFFECT_COUNT];
static int (*blessSharedLimits)[BLESS_EFFECT_COUNT];
static int (*blessTableCaps)[BLESS_EFFECT_COUNT];
static int blessGameCaps[BLESS_EFFECT_COUNT];
static short blessLimitClass[BLESS_PLAYERS];
static unsigned blessPlayerRoutes[BLESS_PLAYERS];
static unsigned long long blessPlayerFlags[BLESS_PLAYERS], blessPlayerMoves[BLESS_PLAYERS];
static int blessEntryPlayers;

typedef struct {
    short player, pool;
    unsigned routes;
    unsigned long long flags, moves;
    int sums[BLESS_EFFECT_COUNT], limits[BLESS_EFFECT_COUNT];
} BlessOwnRow;
static BlessOwnRow *blessOwnRows;
static int blessOwnRowCount, blessOwnRowCapacity;
static unsigned blessPlayerOwnRoutes[BLESS_PLAYERS];

static short (*blessMarks)[BLESS_MARKS_MAX];
static int blessMarkSize;
static int blessItemMarksHeld;
typedef struct { int holder, pool, line; char mod[64]; } BlessMarkLine;
static BlessMarkLine *blessMarkLines;
static int blessMarkLineCount, blessMarkLineCapacity;
static int blessPoolsState;
static void applyBlessScriptLines(void);
static int installBlessPools(void);
static void installBlessRoutes(unsigned routes);

// ---- The pools ----------------------------------------------------------------------------------
static const char *const BLESS_GAME_POOL_NAMES[BLESS_GAME_POOLS] = {"Blessed", "Dark Blessing"};

typedef struct { const char *effect; short chance; int amount, cap; } BlessSeed;
static const BlessSeed BLESS_EL_SEEDS[] = {
    {"morale", 126, 1, 3}, {"hp", 252, 1, 50}, {"mr", 126, 1, 3}, {"str", 126, 1, 1},
    {"str", 10, 1, 2}, {"protection", 10, 1, 2}, {"awe", 10, 1, 3}, {"fireaura", 10, 2, 3}, {"pierceres", 10, 1, 1},
    {"Divine Protection", 10, 3, 6}, {"holyvengeance", 10, 1, 3},
};
static const BlessSeed BLESS_DARK_SEEDS[] = {
    {"str", 1, 1, 4}, {"protection", 1, 1, 3}, {"fear", 1, 1, 1}, {"fireaura", 1, 2, 6}, {"fireres", 1, 50, 100}, {"coldres", 1, 50, 100},
    {"shockres", 1, 50, 50}, {"poisonres", 1, 50, 50}, {"varregen", 1, 5, 10}, {"acutesenses", 1, 1, 1}, {"hp", 3, 2, 80},
};

static const BlessSeed BLESS_TATTOO_SEEDS[] = {
    {"str", 0, 1, 4}, {"morale", 0, 1, 9}, {"fireres", 0, 50, 100}, {"poisonres", 0, 50, 50}, {"mr", 0, 1, 4}, {"varregen", 0, 5, 10},
};

static void noteGameBlessCaps(const BlessSeed *seeds, size_t n) {
    for (size_t i = 0; i < n; i++) {
        int e = blessEffectNamed(seeds[i].effect, strpbrk(seeds[i].effect, " ABCDEFGHIJKLMNOPQRSTUVWXYZ") != NULL);
        if (e >= 0 && seeds[i].cap > blessGameCaps[e]) blessGameCaps[e] = seeds[i].cap;
    }
}

static void seedGameBlessPool(int pool) {
    const BlessSeed *seeds = pool == 0 ? BLESS_EL_SEEDS : BLESS_DARK_SEEDS;
    int n = pool == 0 ? (int)(sizeof BLESS_EL_SEEDS / sizeof BLESS_EL_SEEDS[0]) : (int)(sizeof BLESS_DARK_SEEDS / sizeof BLESS_DARK_SEEDS[0]);
    BlessPool *p = &blessPools[pool];
    p->lineCount = 0, p->touched = 0, p->declared = 1, p->changer[0] = '\0';
    for (int i = 0; i < n; i++) {
        const char *name = seeds[i].effect;
        int e = blessEffectNamed(name, strchr(name, ' ') || (name[0] >= 'A' && name[0] <= 'Z'));
        if (e < 0) continue;
        p->lines[p->lineCount++] = (BlessLine){(short)e, seeds[i].chance, seeds[i].amount, seeds[i].cap, 1};
    }
}

static int ensureBlessPools(void) {
    if (blessPools) return 1;
    blessPools = calloc(BLESS_POOL_SLOTS, sizeof *blessPools);
    blessSums = calloc(BLESS_PLAYERS, sizeof *blessSums);
    blessSharedLimits = calloc(BLESS_PLAYERS, sizeof *blessSharedLimits);
    blessTableCaps = calloc(BLESS_PLAYERS, sizeof *blessTableCaps);
    if (!blessPools || !blessSums || !blessSharedLimits || !blessTableCaps) {
        free(blessPools), free(blessSums), free(blessSharedLimits), free(blessTableCaps);
        blessPools = NULL, blessSums = blessSharedLimits = blessTableCaps = NULL;
        writeLogError("bless_pools_refused", "reason=out_of_memory");
        return 0;
    }
    for (int p = 0; p < BLESS_POOL_SLOTS; p++) resetBlessLook(&blessPools[p].look);
    for (int g = 0; g < BLESS_GAME_POOLS; g++) {
        snprintf(blessPools[g].name, sizeof blessPools[g].name, "%s", BLESS_GAME_POOL_NAMES[g]);
        seedGameBlessPool(g);
    }
    noteGameBlessCaps(BLESS_EL_SEEDS, sizeof BLESS_EL_SEEDS / sizeof BLESS_EL_SEEDS[0]);
    noteGameBlessCaps(BLESS_DARK_SEEDS, sizeof BLESS_DARK_SEEDS / sizeof BLESS_DARK_SEEDS[0]);
    noteGameBlessCaps(BLESS_TATTOO_SEEDS, sizeof BLESS_TATTOO_SEEDS / sizeof BLESS_TATTOO_SEEDS[0]);
    blessPoolCount = BLESS_GAME_POOLS;
    return 1;
}

static int findBlessPool(const char *name) {
    for (int p = 0; blessPools && p < blessPoolCount; p++)
        if (!strcasecmp(blessPools[p].name, name)) return p;
    return -1;
}

static int addBlessPool(const char *name) {
    if (!ensureBlessPools() || blessPoolCount >= BLESS_POOL_SLOTS) return -1;
    BlessPool *p = &blessPools[blessPoolCount];
    memset(p, 0, sizeof *p);
    resetBlessLook(&p->look);
    snprintf(p->name, sizeof p->name, "%s", name);
    return blessPoolCount++;
}

static void noteBlessPoolChanger(BlessPool *p, const char *mod) {
    if (!p->changer[0]) snprintf(p->changer, sizeof p->changer, "%s", mod);
    else if (strcmp(p->changer, mod)) snprintf(p->changer, sizeof p->changer, "%s", BLESS_CHANGERS);
}

static const char *blessPoolCause(const BlessPool *p, const char *mod) {
    if (p - blessPools >= BLESS_GAME_POOLS && strcmp(p->mod, mod)) return p->mod;
    return p->changer[0] && strcmp(p->changer, mod) ? p->changer : "-";
}

// ---- A class's own changes to a pool ------------------------------------------------------------------
static BlessClassPool *findBlessClassPool(int cls, int pool) {
    for (int i = 0; i < blessClassPoolCount; i++)
        if (blessClassPools[i].cls == cls && blessClassPools[i].pool == pool) return &blessClassPools[i];
    return NULL;
}

static BlessClassPool *ensureBlessClassPool(int cls, int pool) {
    BlessClassPool *c = findBlessClassPool(cls, pool);
    if (c) return c;
    if (!growList((void **)&blessClassPools, &blessClassPoolCapacity, blessClassPoolCount + 1, sizeof blessClassPools[0])) return NULL;
    c = &blessClassPools[blessClassPoolCount++];
    memset(c, 0, sizeof *c);
    c->cls = (short)cls, c->pool = (short)pool;
    resetBlessLook(&c->look);
    return c;
}

static void dropBlessClassPools(void) {
    for (int i = 0; i < blessClassPoolCount; i++) free(blessClassPools[i].changes), free(blessClassPools[i].lines);
    blessClassPoolCount = blessClassChangeCount = 0;
}

static int blessPlayerClass(int player) {
    if (player < 0 || player >= playerSlotCount()) return 0;
    int cls = PSLOT16(RVA_SLOT_CLASS, player, 2);
    return cls > 0 && cls <= LAST_MOD_CLASS_SLOT ? cls : 0;
}

static const BlessClassPool *blessClassPoolOf(int player, int pool) {
    int cls = blessClassPoolCount ? blessPlayerClass(player) : 0;
    return cls ? findBlessClassPool(cls, pool) : NULL;
}

static const BlessLook *blessSharedLook(int pool) {
    static const BlessLook NONE = {"", "", -1, -1};
    return pool == BLESS_POOL_TATTOO ? &blessTattooLook : blessPools ? &blessPools[pool].look : &NONE;
}

static const char *blessLookName(int player, int pool) {
    const BlessClassPool *c = blessClassPoolOf(player, pool);
    return c && c->look.name[0] ? c->look.name : blessSharedLook(pool)->name;
}

static const char *blessLookDescr(int player, int pool) {
    const BlessClassPool *c = blessClassPoolOf(player, pool);
    return c && c->look.descr[0] ? c->look.descr : blessSharedLook(pool)->descr;
}

static const BlessLook *blessLookPictured(int player, int pool) {
    const BlessClassPool *c = blessClassPoolOf(player, pool);
    return c && (c->look.icon >= 0 || c->look.picture >= 0) ? &c->look : blessSharedLook(pool);
}

static const char *blessShownName(int player, int pool) {
    const char *name = blessLookName(player, pool);
    return name[0] ? name : pool >= BLESS_GAME_POOLS ? blessPools[pool].name : NULL;
}

static int blessClassListed(int player, int pool) {
    const BlessClassPool *c = blessClassPoolOf(player, pool);
    return c && c->listed;
}

static const BlessLine *blessDrawList(int player, int pool, int *count, int *cls) {
    const BlessClassPool *c = blessClassPoolOf(player, pool);
    if (c && c->listed) return *count = c->lineCount, *cls = c->cls, c->lines;
    return *count = blessPools[pool].lineCount, *cls = 0, blessPools[pool].lines;
}

static const char *blessClassCause(const BlessClassPool *c, int at) {
    const char *mod = c->changes[at].mod, *cause = blessPoolCause(&blessPools[c->pool], mod);
    for (int k = 0; k < at && !strcmp(cause, "-"); k++)
        cause = strcmp(c->changes[k].mod, mod) ? c->changes[k].mod : c->changes[k].kind == BLESS_CLASS_COPY ? blessPoolCause(&blessPools[c->changes[k].source], mod) : "-";
    return cause;
}

static void workOutBlessClassLists(void) {
    static const char *const WORDS[] = {"addbless", "removebless", "clearblesspool", "copyblesspool"};
    for (int i = 0; blessPools && i < blessClassPoolCount; i++) {
        BlessClassPool *c = &blessClassPools[i];
        c->listed = c->lineCount = 0;
        if (!c->changeCount || c->pool < 0) continue;
        const BlessPool *p = &blessPools[c->pool];
        if (!c->lines && !(c->lines = malloc(BLESS_POOL_LINES_MAX * sizeof c->lines[0]))) {
            writeLogError("bless_pools_refused", "reason=out_of_memory pool=%.63s class=%d", p->name, c->cls);
            continue;
        }
        int n = p->lineCount, held = 0;
        memcpy(c->lines, p->lines, (size_t)n * sizeof c->lines[0]);
        for (int k = 0; k < c->changeCount; k++) {
            const BlessClassChange *x = &c->changes[k];
            const char *reason = NULL;
            if (x->kind == BLESS_CLASS_ADD) {
                if (n >= BLESS_POOL_LINES_MAX) reason = "too_many_lines";
                else c->lines[n++] = x->line;
            } else if (x->kind == BLESS_CLASS_REMOVE) {
                int kept = 0;
                for (int l = 0; l < n; l++)
                    if (c->lines[l].effect != x->line.effect) c->lines[kept++] = c->lines[l];
                if (kept == n) reason = "not_in_pool";
                n = kept;
            } else if (x->kind == BLESS_CLASS_CLEAR) n = 0;
            else {
                n = blessPools[x->source].lineCount;
                memcpy(c->lines, blessPools[x->source].lines, (size_t)n * sizeof c->lines[0]);
                for (int l = 0; l < n; l++) c->lines[l].game = 0;
            }
            if (!reason) held++;
            else refuseC5mLine(WORDS[x->kind], x->mod, reason, "line=%d pool=%.63s class=%d effect=%s lines_max=%d cause=%s", x->fileLine, p->name, c->cls,
                               x->kind <= BLESS_CLASS_REMOVE ? BLESS_EFFECTS[x->line.effect].name : "-", BLESS_POOL_LINES_MAX, blessClassCause(c, k));
        }
        c->lineCount = n, c->listed = held > 0;
        if (c->listed) writeLog("bless_class_pool_read", "pool=%.63s class=%d lines=%d changes=%d", p->name, c->cls, n, held);
    }
}

// ---- The store: each player's amounts -----------------------------------------------------------------
static int blessListAmount(int player, int e) {
    return blessSums && player >= 0 && player < BLESS_PLAYERS && e >= 0 ? blessSums[player][e] : 0;
}

static BlessOwnRow *blessOwnRow(int player, int pool) {
    for (int i = 0; i < blessOwnRowCount; i++)
        if (blessOwnRows[i].player == player && blessOwnRows[i].pool == pool) return &blessOwnRows[i];
    return NULL;
}

static int blessOwnAmount(int player, int pool, int e) {
    const BlessOwnRow *row = blessOwnRow(player, pool);
    return row && e >= 0 ? row->sums[e] : 0;
}

static unsigned blessSumRoutes(const int *sums, unsigned long long *flags, unsigned long long *moves) {
    unsigned routes = 0;
    *flags = *moves = 0;
    for (int e = 0; e < BLESS_EFFECT_COUNT; e++) {
        if (sums[e] <= 0) continue;
        const BlessEffect *x = &BLESS_EFFECTS[e];
        routes |= 1u << x->route;
        if (x->route == BLESS_ROUTE_FLAG) *flags |= 1ULL << x->bit;
        if (x->route == BLESS_ROUTE_MOVE) *moves |= 1ULL << x->bit;
    }
    return routes;
}

static int blessPoolLimit(int player, int pool, int e, int amount) {
    int count, cls, limit = amount;
    const BlessLine *lines = blessDrawList(player, pool, &count, &cls);
    for (int i = 0; i < count; i++)
        if (lines[i].effect == e && !lines[i].game && lines[i].cap > limit) limit = lines[i].cap;
    return limit;
}

static int blessEntryCounts(const BlessEntry *x) { return !blessPools[x->pool].typed || blessPools[x->pool].declared; }

static void workOutBlessLimits(int player) {
    blessLimitClass[player] = (short)(blessClassPoolCount ? blessPlayerClass(player) : 0);
    if (!blessPlayerOwnRoutes[player]) return;
    memset(blessSharedLimits[player], 0, sizeof blessSharedLimits[player]);
    for (int i = 0; i < blessOwnRowCount; i++)
        if (blessOwnRows[i].player == player) memset(blessOwnRows[i].limits, 0, sizeof blessOwnRows[i].limits);
    for (int i = 0; i < blessEntryCount; i++) {
        const BlessEntry *x = &blessEntries[i];
        if (x->player != player || !blessEntryCounts(x)) continue;
        BlessOwnRow *row = blessPools[x->pool].marked ? blessOwnRow(player, x->pool) : NULL;
        if (blessPools[x->pool].marked && !row) continue;
        int limit = blessPoolLimit(player, x->pool, x->effect, x->amount), *held = row ? row->limits : blessSharedLimits[player];
        if (limit > held[x->effect]) held[x->effect] = limit;
    }
}

static void sumBlessPlayer(int player) {
    if (!blessSums || player < 0 || player >= BLESS_PLAYERS) return;
    int held = blessPlayerRoutes[player] || blessPlayerOwnRoutes[player], kept = 0;
    memset(blessSums[player], 0, sizeof blessSums[player]);
    for (int i = 0; i < blessOwnRowCount; i++)
        if (blessOwnRows[i].player != player) blessOwnRows[kept++] = blessOwnRows[i];
    blessOwnRowCount = kept;
    for (int i = 0; i < blessEntryCount; i++) {
        const BlessEntry *x = &blessEntries[i];
        if (x->player != player || !blessEntryCounts(x)) continue;
        if (!blessPools[x->pool].marked) {
            blessSums[player][x->effect] += x->amount;
            continue;
        }
        BlessOwnRow *row = blessOwnRow(player, x->pool);
        if (!row) {
            if (!growList((void **)&blessOwnRows, &blessOwnRowCapacity, blessOwnRowCount + 1, sizeof blessOwnRows[0])) {
                writeLogError("bless_entry_refused", "reason=out_of_memory player=%d pool=%.63s", player, blessPools[x->pool].name);
                continue;
            }
            row = &blessOwnRows[blessOwnRowCount++];
            memset(row, 0, sizeof *row);
            row->player = (short)player, row->pool = x->pool;
        }
        row->sums[x->effect] += x->amount;
    }
    blessPlayerRoutes[player] = blessSumRoutes(blessSums[player], &blessPlayerFlags[player], &blessPlayerMoves[player]);
    blessPlayerOwnRoutes[player] = 0;
    for (int i = 0; i < blessOwnRowCount; i++) {
        BlessOwnRow *row = &blessOwnRows[i];
        if (row->player != player) continue;
        row->routes = blessSumRoutes(row->sums, &row->flags, &row->moves);
        blessPlayerOwnRoutes[player] |= row->routes;
    }
    workOutBlessLimits(player);
    blessEntryPlayers += (blessPlayerRoutes[player] || blessPlayerOwnRoutes[player]) - held;
    if (blessPlayerRoutes[player] | blessPlayerOwnRoutes[player]) installBlessRoutes(blessPlayerRoutes[player] | blessPlayerOwnRoutes[player]);
    noteWallWordBlessings();
}

static void freshenBlessLimits(int player) {
    if (blessClassPoolCount && blessLimitClass[player] != blessPlayerClass(player)) workOutBlessLimits(player);
}

// ---- The caps of the game's table ------------------------------------------------------------------------
static int blessTableLimit(int player, int e, int value) {
    if (value <= 0) return 0;
    int cap = blessTableCaps[player][e];
    if (!cap) cap = value == 1 && BLESS_EFFECTS[e].gameId == BLESS_START_ID ? 1 : blessGameCaps[e];
    return cap > value ? cap : value;
}

static void noteBlessTableCap(int player, int e, int before, int cap) {
    if (!blessTableCaps || player < 0 || player >= BLESS_PLAYERS || e < 0 || BLESS_EFFECTS[e].route != BLESS_ROUTE_ABILITY) return;
    int held = blessTableLimit(player, e, before);
    blessTableCaps[player][e] = cap > held ? cap : held;
}

static void clearBlessTableCaps(int player) {
    if (!blessTableCaps) return;
    if (player < 0) memset(blessTableCaps, 0, BLESS_PLAYERS * sizeof *blessTableCaps);
    else memset(blessTableCaps[player], 0, sizeof *blessTableCaps);
}

// ---- The marks: holy "<pool>" on a monster or an item ------------------------------------------------------
static int blessItemHolder(int item) { return item >= 0 && item < tableRecords(TABLE_ITEM) ? BLESS_ITEM_MARKS_AT + item : -1; }

static const short *blessMarksOf(int holder) {
    return blessMarks && holder >= 0 && holder < blessMarkSize && blessMarks[holder][0] ? blessMarks[holder] : NULL;
}

static int blessMarkedFor(int holder, int pool) {
    const short *marks = blessMarksOf(holder);
    for (int i = 0; marks && i < BLESS_MARKS_MAX && marks[i]; i++)
        if (marks[i] == pool + 1) return 1;
    return 0;
}

typedef struct { int count; short pools[BLESS_UNIT_MARKS_MAX]; } BlessUnitMarks;
static void addBlessUnitMarks(BlessUnitMarks *m, int holder) {
    const short *marks = blessMarksOf(holder);
    for (int i = 0; marks && i < BLESS_MARKS_MAX && marks[i]; i++) {
        int seen = 0;
        for (int k = 0; k < m->count && !seen; k++) seen = m->pools[k] == marks[i] - 1;
        if (!seen && m->count < BLESS_UNIT_MARKS_MAX) m->pools[m->count++] = (short)(marks[i] - 1);
    }
}

static void readBlessMarks(BlessUnitMarks *m, int monster, int unit) {
    m->count = 0;
    addBlessUnitMarks(m, monster);
    if (!blessItemMarksHeld || unit < 0) return;
    int positions = unitExtraItemCount(unit) ? ITEM_POSITION_MAX : UNIT_ITEM_SLOTS;
    for (int i = 0; i < positions; i++) addBlessUnitMarks(m, blessItemHolder(unitItemAt(unit, i)));
}

static int growBlessMarks(void) {
    if (blessMarks) return 1;
    blessMarks = calloc(BLESS_MARK_HOLDERS, sizeof *blessMarks);
    if (!blessMarks) return 0;
    blessMarkSize = BLESS_MARK_HOLDERS;
    return 1;
}

static const char *addBlessMark(int holder, int pool) {
    if (blessMarkedFor(holder, pool)) return NULL;
    if (!growBlessMarks()) return "out_of_memory";
    short *marks = blessMarks[holder];
    int n = 0;
    while (n < BLESS_MARKS_MAX - 1 && marks[n]) n++;
    marks[n] = (short)(pool + 1);
    return NULL;
}

static void removeBlessMarks(int holder, int pool) {
    if (!blessMarks || holder < 0 || holder >= blessMarkSize) return;
    short *marks = blessMarks[holder];
    int kept = 0;
    for (int i = 0; i < BLESS_MARKS_MAX && marks[i]; i++)
        if (pool >= 0 && marks[i] != pool + 1) marks[kept++] = marks[i];
    while (kept < BLESS_MARKS_MAX) marks[kept++] = 0;
}

static void copyBlessMarks(int source, int target) {
    if (!blessMarks || source < 0 || source >= blessMarkSize || target < 0 || target >= blessMarkSize) return;
    memcpy(blessMarks[target], blessMarks[source], sizeof blessMarks[target]);
}

static void findBlessPoolsMarked(void) {
    if (!blessPools) return;
    for (int p = 0; p < blessPoolCount; p++) blessPools[p].marked = 0;
    blessItemMarksHeld = 0;
    for (int h = 0; h < blessMarkSize; h++)
        for (int i = 0; i < BLESS_MARKS_MAX && blessMarks[h][i]; i++) {
            blessPools[blessMarks[h][i] - 1].marked = 1;
            if (h >= BLESS_ITEM_MARKS_AT) blessItemMarksHeld = 1;
        }
    for (int player = 0; player < BLESS_PLAYERS; player++) sumBlessPlayer(player);
}

static int addBlessEntry(int player, int pool, int e, int amount) {
    for (int i = 0; i < blessEntryCount; i++)
        if (blessEntries[i].player == player && blessEntries[i].pool == pool && blessEntries[i].effect == e) {
            blessEntries[i].amount += amount;
            sumBlessPlayer(player);
            return 1;
        }
    if (!growList((void **)&blessEntries, &blessEntryCapacity, blessEntryCount + 1, sizeof blessEntries[0])) {
        writeLogError("bless_entry_refused", "reason=out_of_memory player=%d entries=%d", player, blessEntryCount);
        return 0;
    }
    blessEntries[blessEntryCount++] = (BlessEntry){(short)player, (short)pool, (short)e, amount};
    sumBlessPlayer(player);
    return 1;
}

static void clearBlessEntries(int player) {
    int kept = 0;
    for (int i = 0; i < blessEntryCount; i++)
        if (player >= 0 && blessEntries[i].player != player) blessEntries[kept++] = blessEntries[i];
    blessEntryCount = kept;
    for (int p = 0; p < BLESS_PLAYERS; p++)
        if (player < 0 || p == player) sumBlessPlayer(p);
}

// ---- The block and its words ----------------------------------------------------------------------
static struct {
    int open, pool, mod;
    unsigned fileId;
    int refused;
    int line;
    int cls;
} blessBlock = {0, -1, -1, 0, 0, 0, 0};

typedef struct { int ritual, pool, line; char mod[64]; } BlessGainLine;
static BlessGainLine *blessGainLines;
static int blessGainLineCount, blessGainLineCapacity;

static void finishBlessBlock(void) { blessBlock.open = 0, blessBlock.pool = -1, blessBlock.cls = 0; }

static void openBlessBlock(int mod, int pool, int refused) {
    blessBlock.open = 1, blessBlock.pool = pool, blessBlock.mod = mod, blessBlock.refused = refused, blessBlock.cls = 0;
    blessBlock.fileId = modFileNow(), blessBlock.line = G32(RVA_MOD_LINE);
}

static int readBlessPoolName(const char *word, const char *args, int mod, char *name) {
    const char *p = args;
    int length = readSpellQuoted(&p, name, BLESS_POOL_NAME_SIZE);
    const char *reason = length <= 0 ? "no_name" : length >= BLESS_POOL_NAME_SIZE ? "name_too_long" : !isLineEnd(p) ? "bad_value" : NULL;
    if (!reason) return 1;
    refuseC5mLine(word, spellModName(mod), reason, "line=%d text=%.60s max=%d", G32(RVA_MOD_LINE), args, BLESS_POOL_NAME_SIZE - 1);
    return 0;
}

static void newblesspoolLine(const char *args, int mod, int level) {
    if (level != 2) return;
    finishSpellBlock();
    finishBlessBlock();
    clearParserCurrentRecords();
    char name[BLESS_POOL_NAME_SIZE];
    if (!readBlessPoolName("newblesspool", args, mod, name)) return openBlessBlock(mod, -1, 1);
    if (!ensureBlessPools()) return openBlessBlock(mod, -1, 1);
    int pool = findBlessPool(name);
    if (pool >= 0 && pool < BLESS_GAME_POOLS) {
        refuseC5mLine("newblesspool", spellModName(mod), "game_pool", "line=%d name=%.63s", G32(RVA_MOD_LINE), name);
        return openBlessBlock(mod, -1, 1);
    }
    if (pool < 0 && (pool = addBlessPool(name)) < 0) {
        refuseC5mLine("newblesspool", spellModName(mod), "too_many_pools", "line=%d name=%.63s max=%d", G32(RVA_MOD_LINE), name, BLESS_POOLS_MAX);
        return openBlessBlock(mod, -1, 1);
    }
    BlessPool *p = &blessPools[pool];
    if (p->declared && strcmp(p->mod, spellModName(mod)))
        writeLog("bless_pool_replaced", "name=%s mod=%s by=%s line=%d", p->name, p->mod, spellModName(mod), G32(RVA_MOD_LINE));
    if (!p->declared) p->typed = isConsoleLineRunning();
    p->declared = 1, p->lineCount = 0, p->changer[0] = '\0';
    resetBlessLook(&p->look);
    snprintf(p->mod, sizeof p->mod, "%s", spellModName(mod));
    openBlessBlock(mod, pool, 0);
    installBlessPools();
}

static void openSelectedBlessPool(const char *word, const char *args, int mod, int cls) {
    char name[BLESS_POOL_NAME_SIZE];
    if (!readBlessPoolName(word, args, mod, name)) return openBlessBlock(mod, -1, 1);
    if (!ensureBlessPools()) return openBlessBlock(mod, -1, 1);
    int pool = !strcasecmp(name, BLESS_TATTOO_NAME) ? BLESS_POOL_TATTOO : findBlessPool(name);
    if (pool != BLESS_POOL_TATTOO && (pool < 0 || !blessPools[pool].declared)) {
        refuseC5mLine(word, spellModName(mod), "unknown_pool", "line=%d name=%.63s", G32(RVA_MOD_LINE), name);
        return openBlessBlock(mod, -1, 1);
    }
    openBlessBlock(mod, pool, 0);
    blessBlock.cls = cls;
    installBlessPools();
}

static void selectglobalblesspoolLine(const char *args, int mod, int level) {
    if (level != 2) return;
    finishSpellBlock();
    finishBlessBlock();
    clearParserCurrentRecords();
    openSelectedBlessPool("selectglobalblesspool", args, mod, 0);
}

static void selectblesspoolLine(const char *args, int mod, int level) {
    if (level != 2) return;
    int cls = G32(RVA_CLASS_CURRENT);
    finishSpellBlock();
    finishBlessBlock();
    clearParserCurrentRecords();
    if (cls < 1 || cls > LAST_MOD_CLASS_SLOT) {
        refuseC5mLine("selectblesspool", spellModName(mod), "no_class", "line=%d for_everyone=selectglobalblesspool text=%.60s", G32(RVA_MOD_LINE), args);
        return openBlessBlock(mod, -1, 1);
    }
    G32(RVA_CLASS_CURRENT) = cls;
    openSelectedBlessPool("selectblesspool", args, mod, cls);
}

static BlessPool *blessBlockPool(const char *word, int mod, int level) {
    if (level != 2) return NULL;
    if (blessBlock.open && !blessBlock.refused && blessBlock.pool >= 0) return &blessPools[blessBlock.pool];
    int tattoo = blessBlock.open && !blessBlock.refused && blessBlock.pool == BLESS_POOL_TATTOO;
    refuseC5mLine(word, spellModName(mod), tattoo ? "look_only" : "no_bless_pool", "line=%d", G32(RVA_MOD_LINE));
    return NULL;
}

static void keepBlessClassChange(const char *word, int mod, int kind, int source, BlessLine line) {
    BlessClassPool *c = blessClassChangeCount < BLESS_CLASS_LINES_MAX ? ensureBlessClassPool(blessBlock.cls, blessBlock.pool) : NULL;
    if (!c || !growList((void **)&c->changes, &c->changeCapacity, c->changeCount + 1, sizeof c->changes[0])) {
        refuseC5mLine(word, spellModName(mod), blessClassChangeCount < BLESS_CLASS_LINES_MAX ? "out_of_memory" : "too_many_lines", "line=%d class=%d lines_max=%d cause=" CAUSE_ALL_MODS,
                      G32(RVA_MOD_LINE), blessBlock.cls, BLESS_CLASS_LINES_MAX);
        return;
    }
    BlessClassChange *x = &c->changes[c->changeCount++];
    x->kind = kind, x->source = source, x->fileLine = G32(RVA_MOD_LINE), x->line = line;
    snprintf(x->mod, sizeof x->mod, "%s", spellModName(mod));
    blessClassChangeCount++;
}

// ---- A pool's name, picture and text ----------------------------------------------------------------
static BlessLook *blessBlockLook(const char *word, int mod) {
    int open = blessBlock.open && !blessBlock.refused && (blessBlock.pool == BLESS_POOL_TATTOO || blessBlock.pool >= 0);
    if (open && blessBlock.cls) {
        BlessClassPool *c = ensureBlessClassPool(blessBlock.cls, blessBlock.pool);
        if (!c) refuseC5mLine(word, spellModName(mod), "out_of_memory", "line=%d class=%d", G32(RVA_MOD_LINE), blessBlock.cls);
        return c ? &c->look : NULL;
    }
    if (open) return blessBlock.pool == BLESS_POOL_TATTOO ? &blessTattooLook : &blessPools[blessBlock.pool].look;
    refuseC5mLine(word, spellModName(mod), "no_bless_pool", "line=%d declaration_line=%d", G32(RVA_MOD_LINE), blessBlock.open ? blessBlock.line : 0);
    return NULL;
}

static void blessLookNameLine(BlessLook *l, const char *word, const char *args, int mod) {
    const char *p = args;
    char name[BLESS_POOL_NAME_SIZE];
    int length = readSpellQuoted(&p, name, sizeof name);
    const char *reason = length <= 0 ? "no_name" : length >= BLESS_POOL_NAME_SIZE ? "name_too_long" : !isLineEnd(p) ? "bad_value" : NULL;
    if (reason) {
        refuseC5mLine(word, spellModName(mod), reason, "line=%d text=%.60s max=%d", G32(RVA_MOD_LINE), args, BLESS_POOL_NAME_SIZE - 1);
        return;
    }
    snprintf(l->name, sizeof l->name, "%s", name);
}

static void blessLookIconLine(BlessLook *l, const char *word, const char *args, int mod) {
    const char *p = args, *reason = NULL;
    int icon = -1, picture = -1;
    if (*p == '"') {
        char file[MAX_PATH], path[MAX_PATH];
        int length = readSpellQuoted(&p, file, sizeof file);
        reason = length <= 0 || !isLineEnd(p) ? "bad_value" : findModImage(modFolder(mod), file, path, sizeof path);
        if (!reason && (picture = addTraitPicture(path)) < 0) reason = "too_many_pictures";
    } else {
        long long n;
        reason = !readSpellNumber(&p, &n) || !isLineEnd(p) || n < 0 || n >= RES_TRS_SPRITES ? "bad_icon" : NULL;
        if (!reason) icon = (int)n;
    }
    if (reason) {
        refuseC5mLine(word, spellModName(mod), reason, "line=%d text=%.60s pictures_max=%d cause=%s", G32(RVA_MOD_LINE), args, TRAIT_LINE_PICTURES,
                      strcmp(reason, "too_many_pictures") ? "-" : CAUSE_ALL_MODS);
        return;
    }
    l->icon = icon, l->picture = picture;
}

static void blessLookDescrLine(BlessLook *l, const char *word, const char *args, int mod) {
    const char *p = args;
    char text[BLESS_DESCR_SIZE];
    int length = readSpellQuoted(&p, text, sizeof text);
    const char *reason = length < 0 || !isLineEnd(p) ? "no_text" : length >= BLESS_DESCR_SIZE ? "text_too_long" : NULL;
    if (reason) {
        refuseC5mLine(word, spellModName(mod), reason, "line=%d text=%.40s max=%d", G32(RVA_MOD_LINE), args, BLESS_DESCR_SIZE - 1);
        return;
    }
    snprintf(l->descr, sizeof l->descr, "%s", text);
}

static void blessnameLine(const char *args, int mod, int level) {
    if (level != 2) return;
    BlessLook *l = blessBlockLook("blessname", mod);
    if (l) blessLookNameLine(l, "blessname", args, mod);
}

static int readBlessEffect(const char **p, const char *word, int mod, const char *args) {
    char name[64];
    skipSpaces(p);
    int quoted = **p == '"';
    if (quoted) {
        if (readSpellQuoted(p, name, sizeof name) <= 0) {
            refuseC5mLine(word, spellModName(mod), "no_effect", "line=%d text=%.60s", G32(RVA_MOD_LINE), args);
            return -1;
        }
    } else {
        size_t len = strcspn(*p, " \t\r\n");
        if (!len) {
            refuseC5mLine(word, spellModName(mod), "no_effect", "line=%d text=%.60s", G32(RVA_MOD_LINE), args);
            return -1;
        }
        snprintf(name, sizeof name, "%.*s", (int)(len < sizeof name ? len : sizeof name - 1), *p);
        *p += len;
    }
    int e = blessEffectNamed(name, quoted);
    if (e >= 0) return e;
    for (size_t i = 0; !quoted && i < sizeof BLESS_LEFT_OUT / sizeof BLESS_LEFT_OUT[0]; i++)
        if (!strcmp(BLESS_LEFT_OUT[i].name, name)) {
            refuseC5mLine(word, spellModName(mod), "left_out", "line=%d effect=%s why=%s", G32(RVA_MOD_LINE), name, BLESS_LEFT_OUT[i].why);
            return -1;
        }
    refuseC5mLine(word, spellModName(mod), "unknown_effect", "line=%d effect=%.63s", G32(RVA_MOD_LINE), name);
    return -1;
}

static void touchBlessPool(BlessPool *p, int mod) {
    if (p - blessPools < BLESS_GAME_POOLS) p->touched = 1;
    noteBlessPoolChanger(p, spellModName(mod));
}

static void addblessLine(const char *args, int mod, int level) {
    BlessPool *p = blessBlockPool("addbless", mod, level);
    if (!p) return;
    const char *at = args;
    int e = readBlessEffect(&at, "addbless", mod, args);
    if (e < 0) return;
    const BlessEffect *x = &BLESS_EFFECTS[e];
    long long chance = 0, amount = x->fixed, cap = x->fixed;
    const char *reason = NULL;
    if (!readSpellNumber(&at, &chance)) reason = "no_chance";
    else if (chance < 1 || chance > BLESS_CHANCE_MAX) reason = "bad_chance";
    else if (x->fixed) {
        skipSpaces(&at);
        if (!isLineEnd(at)) reason = "takes_no_amount";
    } else if (!readSpellNumber(&at, &amount) || !readSpellNumber(&at, &cap)) reason = "no_amount";
    else if (skipSpaces(&at), !isLineEnd(at)) reason = "bad_value";
    else if (amount < 1 || amount > INT_MAX) reason = "bad_amount";
    else if (cap < 1 || cap > INT_MAX) reason = "bad_cap";
    else if (x->capMax && cap > x->capMax) reason = "cap_too_high";
    if (!reason && !blessBlock.cls && p->lineCount >= BLESS_POOL_LINES_MAX) reason = "too_many_lines";
    if (reason) {
        refuseC5mLine("addbless", spellModName(mod), reason, "line=%d pool=%.63s effect=%s text=%.60s chance_max=%d lines_max=%d cap_max=%d cause=%s", G32(RVA_MOD_LINE),
                      p->name, x->name, args, BLESS_CHANCE_MAX, BLESS_POOL_LINES_MAX, x->capMax, strcmp(reason, "too_many_lines") ? "-" : blessPoolCause(p, spellModName(mod)));
        return;
    }
    BlessLine added = {(short)e, (short)chance, (int)amount, (int)cap, 0};
    if (blessBlock.cls) return keepBlessClassChange("addbless", mod, BLESS_CLASS_ADD, -1, added);
    p->lines[p->lineCount++] = added;
    touchBlessPool(p, mod);
}

static void removeblessLine(const char *args, int mod, int level) {
    BlessPool *p = blessBlockPool("removebless", mod, level);
    if (!p) return;
    const char *at = args;
    int e = readBlessEffect(&at, "removebless", mod, args);
    if (e < 0) return;
    skipSpaces(&at);
    if (!isLineEnd(at)) {
        refuseC5mLine("removebless", spellModName(mod), "bad_value", "line=%d text=%.60s", G32(RVA_MOD_LINE), args);
        return;
    }
    if (blessBlock.cls) return keepBlessClassChange("removebless", mod, BLESS_CLASS_REMOVE, -1, (BlessLine){.effect = (short)e});
    int kept = 0;
    for (int i = 0; i < p->lineCount; i++)
        if (p->lines[i].effect != e) p->lines[kept++] = p->lines[i];
    if (kept == p->lineCount) {
        refuseC5mLine("removebless", spellModName(mod), "not_in_pool", "line=%d pool=%.63s effect=%s cause=%s", G32(RVA_MOD_LINE), p->name, BLESS_EFFECTS[e].name,
                      blessPoolCause(p, spellModName(mod)));
        return;
    }
    p->lineCount = kept;
    touchBlessPool(p, mod);
}

static void clearblesspoolLine(const char *args, int mod, int level) {
    BlessPool *p = blessBlockPool("clearblesspool", mod, level);
    if (!p) return;
    skipSpaces(&args);
    if (!isLineEnd(args)) {
        refuseC5mLine("clearblesspool", spellModName(mod), "bad_value", "line=%d text=%.60s", G32(RVA_MOD_LINE), args);
        return;
    }
    if (blessBlock.cls) return keepBlessClassChange("clearblesspool", mod, BLESS_CLASS_CLEAR, -1, (BlessLine){0});
    p->lineCount = 0;
    touchBlessPool(p, mod);
}

static void copyblesspoolLine(const char *args, int mod, int level) {
    BlessPool *p = blessBlockPool("copyblesspool", mod, level);
    if (!p) return;
    const char *at = args;
    char name[BLESS_POOL_NAME_SIZE];
    int length = readSpellQuoted(&at, name, sizeof name), source = length > 0 && length < BLESS_POOL_NAME_SIZE ? findBlessPool(name) : -1;
    const char *reason = length <= 0 ? "no_name" : length >= BLESS_POOL_NAME_SIZE ? "name_too_long" : !isLineEnd(at) ? "bad_value"
                       : source < 0 || !blessPools[source].declared ? "unknown_pool" : &blessPools[source] == p ? "same_pool" : NULL;
    if (reason) {
        refuseC5mLine("copyblesspool", spellModName(mod), reason, "line=%d pool=%.63s text=%.60s", G32(RVA_MOD_LINE), p->name, args);
        return;
    }
    if (blessBlock.cls) return keepBlessClassChange("copyblesspool", mod, BLESS_CLASS_COPY, source, (BlessLine){0});
    p->lineCount = blessPools[source].lineCount;
    memcpy(p->lines, blessPools[source].lines, (size_t)p->lineCount * sizeof p->lines[0]);
    for (int i = 0; i < p->lineCount; i++) p->lines[i].game = 0;
    touchBlessPool(p, mod);
    if (strcmp(blessPoolCause(&blessPools[source], spellModName(mod)), "-")) noteBlessPoolChanger(p, BLESS_CHANGERS);
}

static const char *gainblessPoolLine(const char *args, int mod) {
    static char gameLine[48];
    const char *p = args;
    char name[BLESS_POOL_NAME_SIZE];
    long long percent = -1;
    int length = readSpellQuoted(&p, name, sizeof name);
    const char *reason = length <= 0 ? "no_name" : length >= BLESS_POOL_NAME_SIZE ? "name_too_long"
                       : !readSpellNumber(&p, &percent) || (skipSpaces(&p), !isLineEnd(p)) || percent < 0 || percent > 100 ? "bad_value" : NULL;
    int record = G32(RVA_RITUAL_CURRENT);
    if (!reason && (record < 0 || record >= ritualSlotCount())) reason = "no_ritual";
    if (!reason && !ensureBlessPools()) reason = "out_of_memory";
    int pool = reason ? -1 : findBlessPool(name);
    if (!reason && pool >= 0 && pool < BLESS_GAME_POOLS) {
        snprintf(gameLine, sizeof gameLine, "%s %lld", pool == 0 ? "gainbless" : "gaindarkbless", percent);
        return gameLine;
    }
    if (!reason && pool < 0 && (pool = addBlessPool(name)) < 0) reason = "too_many_pools";
    if (!reason && !growList((void **)&blessGainLines, &blessGainLineCapacity, blessGainLineCount + 1, sizeof blessGainLines[0])) reason = "out_of_memory";
    if (!reason && blessGainLineCount >= BLESS_GAIN_LINES_MAX) reason = "too_many_lines";
    if (!reason && !addRitualWordEffect(record, RITUAL_FX_BLESS_KIND, BLESS_KIND_FIRST + (long long)pool * BLESS_KIND_STEP + percent)) reason = "too_many_effects";
    if (reason) {
        refuseC5mLine("gainbless", spellModName(mod), reason, "line=%d text=%.60s name_max=%d pools_max=%d cause=%s", G32(RVA_MOD_LINE), args,
                      BLESS_POOL_NAME_SIZE - 1, BLESS_POOLS_MAX, strcmp(reason, "too_many_lines") ? "-" : CAUSE_ALL_MODS);
        return NULL;
    }
    BlessGainLine *g = &blessGainLines[blessGainLineCount++];
    g->ritual = record, g->pool = pool, g->line = G32(RVA_MOD_LINE);
    snprintf(g->mod, sizeof g->mod, "%s", spellModName(mod));
    installBlessPools();
    return NULL;
}

static int isBlessPoolOpener(const char *line, size_t len) {
    return spellWordIs(line, len, "newblesspool") || spellWordIs(line, len, "selectglobalblesspool") || spellWordIs(line, len, "selectblesspool");
}

static int isBlessBlockWord(const char *line, size_t len) {
    return spellWordIs(line, len, "addbless") || spellWordIs(line, len, "removebless") || spellWordIs(line, len, "clearblesspool") ||
           isBlessPoolOpener(line, len) || spellWordIs(line, len, "blessname") || spellWordIs(line, len, "copyblesspool");
}

static int isBlessLookWord(const char *line, size_t len) { return spellWordIs(line, len, "icon") || spellWordIs(line, len, "descr"); }

static const char *holyPoolLine(const char *args, int mod) {
    const char *p = args;
    char name[BLESS_POOL_NAME_SIZE];
    int length = readSpellQuoted(&p, name, sizeof name), on = length > 0 ? readOnOff(p) : -1;
    int holder = monsterRecord(G32(RVA_MONSTER_CURRENT)) ? G32(RVA_MONSTER_CURRENT) : blessItemHolder(G32(RVA_ITEM_CURRENT));
    const char *reason = length <= 0 ? "no_name" : length >= BLESS_POOL_NAME_SIZE ? "name_too_long" : on < 0 ? "bad_value" : NULL;
    if (!reason && !strcasecmp(name, BLESS_GAME_POOL_NAMES[0])) return on ? "holy" : "holy 0";
    if (!reason && (!strcasecmp(name, BLESS_GAME_POOL_NAMES[1]) || !strcasecmp(name, BLESS_TATTOO_NAME))) reason = "game_pool";
    if (!reason && holder < 0) reason = "no_monster_or_item";
    if (!reason && !ensureBlessPools()) reason = "out_of_memory";
    int pool = reason ? -1 : findBlessPool(name);
    if (!reason && !on) {
        removeBlessMarks(holder, pool >= 0 ? pool : BLESS_POOL_SLOTS);
        return NULL;
    }
    if (!reason && pool < 0 && (pool = addBlessPool(name)) < 0) reason = "too_many_pools";
    if (!reason && blessMarkLineCount >= BLESS_MARK_LINES_MAX) reason = "too_many_lines";
    if (!reason && !growList((void **)&blessMarkLines, &blessMarkLineCapacity, blessMarkLineCount + 1, sizeof blessMarkLines[0])) reason = "out_of_memory";
    if (!reason) reason = addBlessMark(holder, pool);
    if (reason) {
        refuseC5mLine("holy", spellModName(mod), reason, "line=%d text=%.60s name_max=%d pools_max=%d cause=%s", G32(RVA_MOD_LINE), args,
                      BLESS_POOL_NAME_SIZE - 1, BLESS_POOLS_MAX, strcmp(reason, "too_many_lines") ? "-" : CAUSE_ALL_MODS);
        return NULL;
    }
    BlessMarkLine *l = &blessMarkLines[blessMarkLineCount++];
    l->holder = holder, l->pool = pool, l->line = G32(RVA_MOD_LINE);
    snprintf(l->mod, sizeof l->mod, "%s", spellModName(mod));
    installBlessPools();
    return NULL;
}

static int isHolyPoolLine(const char *line, size_t len) {
    if (!spellWordIs(line, len, "holy")) return 0;
    const char *args = line + len;
    skipSpaces(&args);
    return *args == '"';
}

static void clearMonsterBlessMarks(int monster) { removeBlessMarks(monster, -1); }

static void clearItemBlessMarks(int item) { removeBlessMarks(blessItemHolder(item), -1); }
static void copyItemBlessMarks(int source, int target) { copyBlessMarks(blessItemHolder(source), blessItemHolder(target)); }

static int isGainblessPoolLine(const char *line, size_t len) {
    if (!spellWordIs(line, len, "gainbless")) return 0;
    const char *args = line + len;
    skipSpaces(&args);
    return *args == '"';
}

static const char *blessPoolLineHook(const char *line, size_t len, int mod, int level) {
    if (level != 2) return line;
    if (blessBlock.open && (blessBlock.mod != mod || blessBlock.fileId != modFileNow())) finishBlessBlock();
    if (blessBlock.open && isBlessLookWord(line, len)) {
        const char *args = line + len, *word = spellWordIs(line, len, "icon") ? "icon" : "descr";
        skipSpaces(&args);
        BlessLook *l = blessBlockLook(word, mod);
        if (l && word[0] == 'i') blessLookIconLine(l, word, args, mod);
        else if (l) blessLookDescrLine(l, word, args, mod);
        return NULL;
    }
    if (blessBlock.open && !isBlessBlockWord(line, len)) {
        int end = isEndLine(line, len);
        finishBlessBlock();
        if (end) return NULL;
    }
    if (blessBlock.open && blessBlock.refused && isBlessBlockWord(line, len) && !isBlessPoolOpener(line, len)) {
        char word[16];
        snprintf(word, sizeof word, "%.*s", (int)(len < sizeof word ? len : sizeof word - 1), line);
        refuseC5mLine(word, spellModName(mod), "no_bless_pool", "line=%d declaration_line=%d", G32(RVA_MOD_LINE), blessBlock.line);
        return NULL;
    }
    if (isGainblessPoolLine(line, len)) {
        const char *args = line + len;
        skipSpaces(&args);
        return gainblessPoolLine(args, mod);
    }
    if (isHolyPoolLine(line, len)) {
        const char *args = line + len;
        skipSpaces(&args);
        return holyPoolLine(args, mod);
    }
    return line;
}

static int declinedBlessPoolLine(const char *line, size_t len, int mod, int level) {
    static int inBlock, blockMod = -1, blockLevel = -1;
    if (mod != blockMod || level != blockLevel) inBlock = 0;
    blockMod = mod, blockLevel = level;
    if (isBlessBlockWord(line, len)) inBlock = inBlock || isBlessPoolOpener(line, len);
    else if (!inBlock || !isBlessLookWord(line, len)) inBlock = 0;
    if (isHolyPoolLine(line, len)) {
        const char *name = strchr(line, '"') + 1;
        size_t n = strlen(BLESS_GAME_POOL_NAMES[0]);
        return strncasecmp(name, BLESS_GAME_POOL_NAMES[0], n) || name[n] != '"';
    }
    return (inBlock && isBlessLookWord(line, len)) || isGainblessPoolLine(line, len);
}

static void blessPoolsBeforePass(int level) {
    if (level != 2) return;
    finishBlessBlock();
    blessBlock.refused = 0;
    blessGainLineCount = blessMarkLineCount = 0;
    if (blessMarks) memset(blessMarks, 0, (size_t)blessMarkSize * sizeof *blessMarks);
    resetBlessLook(&blessTattooLook);
    dropBlessClassPools();
    if (!blessPools) return;
    for (int p = BLESS_GAME_POOLS; p < blessPoolCount; p++) blessPools[p].declared = 0, blessPools[p].lineCount = 0, blessPools[p].touched = 0, blessPools[p].changer[0] = '\0';
    for (int p = 0; p < blessPoolCount; p++) resetBlessLook(&blessPools[p].look);
    for (int g = 0; g < BLESS_GAME_POOLS; g++) seedGameBlessPool(g);
}

static void blessPoolsAfterPass(int level) {
    if (level != 2) return;
    finishBlessBlock();
    applyBlessScriptLines();
    workOutBlessClassLists();
    for (int i = 0; i < blessMarkLineCount; i++) {
        const BlessMarkLine *l = &blessMarkLines[i];
        if (blessPools[l->pool].declared || !blessMarkedFor(l->holder, l->pool)) continue;
        int item = l->holder - BLESS_ITEM_MARKS_AT;
        refuseC5mLine("holy", l->mod, "unknown_pool", "line=%d pool=%.63s %s=%d", l->line, blessPools[l->pool].name, item >= 0 ? "item" : "monster",
                      item >= 0 ? item : l->holder);
        removeBlessMarks(l->holder, l->pool);
    }
    findBlessPoolsMarked();
    for (int i = 0; i < blessGainLineCount; i++) {
        const BlessGainLine *g = &blessGainLines[i];
        if (blessPools[g->pool].declared) continue;
        refuseC5mLine("gainbless", g->mod, "unknown_pool", "line=%d pool=%.63s ritual=%.48s", g->line, blessPools[g->pool].name,
                      (const char *)ritualWordRecord(g->ritual));
    }
    for (int p = 0; blessPools && p < blessPoolCount; p++)
        if (blessPools[p].declared && (p >= BLESS_GAME_POOLS ? 1 : blessPools[p].touched))
            writeLog("bless_pool_read", "pool=%.63s lines=%d game_pool=%d own_units=%d mod=%s", blessPools[p].name, blessPools[p].lineCount,
                     p < BLESS_GAME_POOLS, blessPools[p].marked, p < BLESS_GAME_POOLS ? "-" : blessPools[p].mod);
}

// ---- Saves and turn files: BLSS -----------------------------------------------------------------------
static int turnFileReadPlayer(void);

static int blessEntryWritten(const BlessEntry *e) { return !blessPools[e->pool].typed && (saveTailPlayer < 0 || e->player == saveTailPlayer); }

static int blessOwnPoolDeclared(void) {
    for (int p = BLESS_GAME_POOLS; p < blessPoolCount; p++)
        if (blessPools[p].marked && blessPools[p].declared && !blessPools[p].typed) return 1;
    return 0;
}

static int writeBlessTableCaps(SaveBuffer *chunk) {
    int caps = 0;
    if (!blessTableCaps || !blessOwnPoolDeclared()) return 0;
    for (int player = 0; player < BLESS_PLAYERS; player++) {
        if (saveTailPlayer >= 0 && player != saveTailPlayer) continue;
        for (int e = 0; e < BLESS_EFFECT_COUNT; e++) {
            if (!blessTableCaps[player][e]) continue;
            caps++;
            if (!chunk) continue;
            saveBufferInt(chunk, player);
            saveBufferInt(chunk, e);
            saveBufferInt(chunk, blessTableCaps[player][e]);
        }
    }
    return caps;
}

static void addBlessPoolsChunk(SaveList *list) {
    int turn = saveTailPlayer >= 0;
    if (turn && netRoleNow() != NET_ROLE_CLIENT) return;
    int entries = 0;
    for (int i = 0; i < blessEntryCount; i++) entries += blessEntryWritten(&blessEntries[i]);
    int caps = writeBlessTableCaps(NULL);
    if (!entries && !caps) return;
    SaveBuffer chunk = {0};
    saveBufferInt(&chunk, BLESS_POOLS_VERSION);
    saveBufferInt(&chunk, blessPoolCount);
    for (int p = 0; p < blessPoolCount; p++) saveBufferString(&chunk, blessPools[p].name);
    saveBufferInt(&chunk, BLESS_EFFECT_COUNT);
    for (int e = 0; e < BLESS_EFFECT_COUNT; e++) saveBufferString(&chunk, BLESS_EFFECTS[e].name);
    saveBufferInt(&chunk, entries);
    for (int i = 0; i < blessEntryCount; i++) {
        const BlessEntry *e = &blessEntries[i];
        if (!blessEntryWritten(e)) continue;
        saveBufferInt(&chunk, e->player);
        saveBufferInt(&chunk, e->pool);
        saveBufferInt(&chunk, e->effect);
        saveBufferInt(&chunk, e->amount);
    }
    if (caps) saveBufferInt(&chunk, caps), writeBlessTableCaps(&chunk);
    writeLog("bless_pools_written", "file=%s entries=%d bytes=%zu caps=%d", turn ? "turn" : "save", entries, chunk.size, caps);
    saveListAdd(list, SAVE_TAG_BLSS, &chunk);
}

static void useBlessPoolsChunk(const SaveChunk *chunk, SaveFile kind) {
    int turn = kind == SAVE_FILE_TURN, player = turn ? turnFileReadPlayer() : -1;
    if (turn && !chunk) return;
    if (turn && (netRoleNow() != NET_ROLE_HOST || player < 0)) {
        writeLogWarning("bless_pools_refused", "reason=not_the_host_read");
        return;
    }
    if (!turn) clearBlessTableCaps(-1);
    if (!chunk) {
        if (blessEntryCount) clearBlessEntries(-1);
        return;
    }
    SaveCursor c = {chunk->payload, chunk->payload + chunk->size, 0};
    int version = saveCursorInt(&c), pools = saveCursorInt(&c);
    if (c.failed || version != BLESS_POOLS_VERSION || pools < 0 || pools > BLESS_POOL_SLOTS || !ensureBlessPools()) {
        writeLogWarning("bless_pools_read", "file=%s reason=%s version=%d", SAVE_FILE_NAMES[kind],
                        !c.failed && version != BLESS_POOLS_VERSION ? "other_version" : "bad_chunk", version);
        if (!turn) clearBlessEntries(-1);
        return;
    }
    int poolOf[BLESS_POOL_SLOTS], effectOf[BLESS_EFFECT_COUNT * 4];
    char name[SAVE_STRING_MAX + 1];
    for (int p = 0; p < pools && !c.failed; p++) {
        saveCursorString(&c, name, sizeof name);
        int at = findBlessPool(name);
        poolOf[p] = at >= 0 ? at : addBlessPool(name);
        if (poolOf[p] >= 0 && !blessPools[poolOf[p]].declared) blessPools[poolOf[p]].typed = 0;
    }
    int effects = saveCursorInt(&c);
    if (effects < 0 || effects > BLESS_EFFECT_COUNT * 4) c.failed = 1;
    for (int e = 0; e < effects && !c.failed; e++) {
        saveCursorString(&c, name, sizeof name);
        int quoted = strpbrk(name, " ABCDEFGHIJKLMNOPQRSTUVWXYZ") != NULL;
        effectOf[e] = blessEffectNamed(name, quoted);
    }
    int entries = saveCursorInt(&c);
    if (c.failed || entries < 0 || entries > chunk->size / 16) {
        writeLogWarning("bless_pools_read", "file=%s reason=bad_chunk version=%d", SAVE_FILE_NAMES[kind], version);
        if (!turn) clearBlessEntries(-1);
        return;
    }
    clearBlessEntries(turn ? player : -1);
    int read = 0, skipped = 0, done = 0;
    for (; done < entries; done++) {
        int who = saveCursorInt(&c), pool = saveCursorInt(&c), effect = saveCursorInt(&c), amount = saveCursorInt(&c);
        if (c.failed) break;
        if (who < 0 || who >= BLESS_PLAYERS || pool < 0 || pool >= pools || poolOf[pool] < 0 || effect < 0 || effect >= effects ||
            effectOf[effect] < 0 || amount < 1 || (turn && who != player)) {
            skipped++;
            continue;
        }
        if (!addBlessEntry(who, poolOf[pool], effectOf[effect], amount)) break;
        read++;
    }
    int caps = done == entries && !c.failed && c.at < c.end ? saveCursorInt(&c) : 0;
    if (caps > 0 && turn) clearBlessTableCaps(player);
    for (int i = 0; i < caps && !c.failed; i++) {
        int who = saveCursorInt(&c), effect = saveCursorInt(&c), cap = saveCursorInt(&c);
        if (c.failed) break;
        if (who < 0 || who >= BLESS_PLAYERS || effect < 0 || effect >= effects || effectOf[effect] < 0 || cap < 1 || (turn && who != player)) skipped++;
        else blessTableCaps[who][effectOf[effect]] = cap;
    }
    if (read) installBlessPools();
    if (c.failed) writeLogWarning("bless_pools_read", "file=%s reason=bad_chunk read=%d", SAVE_FILE_NAMES[kind], read);
    else if (skipped) writeLogWarning("bless_pools_read", "file=%s reason=bad_entries read=%d skipped=%d player=%d", SAVE_FILE_NAMES[kind], read, skipped, player);
    else writeLog("bless_pools_read", "file=%s read=%d player=%d caps=%d", SAVE_FILE_NAMES[kind], read, player, caps);
}
