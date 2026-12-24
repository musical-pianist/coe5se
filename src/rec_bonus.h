#pragma once

#define REC_BONUS_AMOUNT_MAX   100
#define REC_BONUS_CAP_MAX      1000
#define REC_BONUS_NO_CAP       -1
#define REC_BONUS_MESSAGE_BELOW 41

#define TERRAIN_REC_WORD "terrainrec"

enum { REC_BONUS_TEMPLES, REC_BONUS_LIBRARIES, REC_BONUS_ATAVI, REC_BONUS_TERRAIN, REC_BONUS_UNITS, REC_BONUS_KINDS };

static const struct {
    const char *word;
    int flag;
} REC_BONUS_WORDS[REC_BONUS_KINDS] = {
    {"templerec", 0x20},
    {"libraryrec", 0x40},
    {"atavirec", 0x40000},
    {TERRAIN_REC_WORD, 0},
    {"reclimiter", 0},
};

#define REC_BONUS_TERRAIN_LIST -2

typedef struct {
    int cls, offer, kind;
    int slot;
    int amount, cap;
} RecBonus;

static struct {
    RecBonus *list;
    int count, capacity;
} recBonus;

static struct RecBonusRoll recBonusRoll;

static int recBonusGameCount(int player, int kind, const char *name);
static int (*recBonusCountOf)(int player, int kind, const char *name) = recBonusGameCount;
static int installRecBonusUnitsHooks(void);

static int recBonusGameSquares(int player, int terrain) {
    return GAME_FN(int (*)(int, int, int, int), RVA_COUNT_SQUARES_OF_TERRAIN)(player, terrain, -1, 0);
}
static int (*recBonusSquaresOf)(int player, int terrain) = recBonusGameSquares;

// ---- Reading the lines ---------------------------------------------------------------------------
static RecBonus *findRecBonus(int cls, int offer, int kind, int slot) {
    for (int i = 0; i < recBonus.count; i++) {
        RecBonus *b = &recBonus.list[i];
        if (b->cls == cls && b->offer == offer && b->kind == kind && b->slot == slot) return b;
    }
    return NULL;
}

static void dropRecBonus(RecBonus *b) {
    *b = recBonus.list[--recBonus.count];
}

static void dropClassRecBonuses(int cls) {
    for (int i = recBonus.count - 1; i >= 0; i--)
        if (recBonus.list[i].cls == cls) dropRecBonus(&recBonus.list[i]);
}

static void moveTerrainListRecBonuses(int from, int to) {
    for (int i = recBonus.count - 1; i >= 0; i--) {
        RecBonus *b = &recBonus.list[i];
        if (b->cls != REC_BONUS_TERRAIN_LIST || b->offer != from) continue;
        if (to < 0) dropRecBonus(b);
        else b->offer = to;
    }
}

static int setRecBonus(int cls, int offer, int kind, int slot, int amount, int cap) {
    RecBonus *b = findRecBonus(cls, offer, kind, slot);
    if (!b) {
        if (recBonus.count == recBonus.capacity) {
            int capacity = recBonus.capacity ? recBonus.capacity * 2 : 64;
            RecBonus *list = realloc(recBonus.list, (size_t)capacity * sizeof *list);
            if (!list) return 0;
            recBonus.list = list, recBonus.capacity = capacity;
        }
        b = &recBonus.list[recBonus.count++];
    }
    *b = (RecBonus){cls, offer, kind, slot, amount, cap};
    return 1;
}

static int readRecBonusNumbers(const char *p, int *amount, int *cap) {
    skipSpaces(&p);
    if (!isdigit((unsigned char)*p) && !((*p == '-' || *p == '+') && isdigit((unsigned char)p[1]))) return 0;
    *cap = REC_BONUS_NO_CAP;
    if (!readInt(&p, amount)) return -1;
    skipSpaces(&p);
    if (!isLineEnd(p) && !readInt(&p, cap)) return -1;
    if (!isLineEnd(p)) return -1;
    if (*amount < 0 || *amount > REC_BONUS_AMOUNT_MAX) return -1;
    if (*cap != REC_BONUS_NO_CAP && (*cap < 0 || *cap > REC_BONUS_CAP_MAX)) return -1;
    return 1;
}

static const char *readRecLimiterText(const char *args, char *text, size_t size) {
    const char *open = strchr(args, '"');
    const char *close = open ? strchr(open + 1, '"') : NULL;
    if (!close) return NULL;
    snprintf(text, size, "%.*s", (int)(close - open - 1), open + 1);
    return close + 1;
}

static void readRecBonusWord(int kind, const char *args, int cls, int offer, int slot, int mod) {
    const char *word = REC_BONUS_WORDS[kind].word, *raw = args;
    char text[MONSTER_NAME_SIZE + 1];
    if (kind == REC_BONUS_UNITS) {
        args = readRecLimiterText(args, text, sizeof text);
        if (!args) return;
    }
    int amount = 0, cap = 0, numbers = readRecBonusNumbers(args, &amount, &cap);
    RecBonus *old = findRecBonus(cls, offer, kind, slot);
    if (old) dropRecBonus(old);
    if (!numbers) return;
    if (numbers < 0 || (kind == REC_BONUS_UNITS && text[0] != '$')) {
        refuseC5mLine(word, spellModName(mod), "bad_value", "line=%d text=%.40s", G32(RVA_MOD_LINE), raw);
        return;
    }
    if (!setRecBonus(cls, offer, kind, slot, amount, cap)) {
        refuseC5mLine(word, spellModName(mod), "out_of_memory", "line=%d", G32(RVA_MOD_LINE));
        return;
    }
    int hooked = kind == REC_BONUS_UNITS ? installRecBonusUnitsHooks() : installShopOfferHooks();
    if (!hooked) refuseC5mLine(word, spellModName(mod), "site_unavailable", "line=%d", G32(RVA_MOD_LINE));
}

static void readTerrainRecWord(const char *args, int cls, int offer, int mod) {
    const char *p = args;
    int terrain = -1, amount = 0, cap = 0;
    if (!readInt(&p, &terrain) || terrain < 0 || terrain >= TERRAIN_TABLE_MAX || readRecBonusNumbers(p, &amount, &cap) != 1) {
        refuseC5mLine(TERRAIN_REC_WORD, spellModName(mod), "bad_value", "line=%d text=%.40s", G32(RVA_MOD_LINE), args);
        return;
    }
    if (!setRecBonus(cls, offer, REC_BONUS_TERRAIN, terrain, amount, cap)) {
        refuseC5mLine(TERRAIN_REC_WORD, spellModName(mod), "out_of_memory", "line=%d", G32(RVA_MOD_LINE));
        return;
    }
    if (!installShopOfferHooks()) refuseC5mLine(TERRAIN_REC_WORD, spellModName(mod), "site_unavailable", "line=%d", G32(RVA_MOD_LINE));
}

static int recBonusKindOf(const char *line, size_t len) {
    int kind = 0;
    while (kind < REC_BONUS_KINDS && (strlen(REC_BONUS_WORDS[kind].word) != len || strncmp(REC_BONUS_WORDS[kind].word, line, len))) kind++;
    return kind;
}

static void recBonusLineHook(const char *line, size_t len, int mod, int level) {
    if (level != 2) return;
    int cls = G32(RVA_CLASS_CURRENT), offer = G32(RVA_CLASS_LAST_RECRUIT);
    if (len == sizeof "clearrec" - 1 && !strncmp(line, "clearrec", len)) {
        dropClassRecBonuses(cls);
        return;
    }
    int kind = recBonusKindOf(line, len);
    if (kind == REC_BONUS_KINDS) return;
    if (cls < 0 || offer < 0 || cls >= tableRecords(TABLE_CLASS_RECRUITS) || offer >= CLASS_RECRUITS_MAX) return;
    int slot = -1;
    if (kind == REC_BONUS_UNITS) {
        slot = G32(RVA_RECLIMITER_COUNT);
        if (slot < 0 || slot >= RECRUIT_LIMITERS_MAX) return;
    }
    readRecBonusWord(kind, line + len, cls, offer, slot, mod);
}

static int terrainRecLineHook(const char *line, size_t len, int mod, int level) {
    if (level != 2 || recBonusKindOf(line, len) != REC_BONUS_TERRAIN) return 0;
    int cls = G32(RVA_CLASS_CURRENT), offer = G32(RVA_CLASS_LAST_RECRUIT);
    if (cls < 0 || cls >= tableRecords(TABLE_CLASS_RECRUITS)) return 0;
    if (offer < 0 || offer >= CLASS_RECRUITS_MAX) return 1;
    readTerrainRecWord(line + len, cls, offer, mod);
    return 1;
}

static void recBonusBeforePass(int level) {
    if (level != 2) return;
    recBonus.count = 0;
}

// ---- The shop's roll -----------------------------------------------------------------------------
static int recBonusGameCount(int player, int kind, const char *name) {
    if (kind == REC_BONUS_LIBRARIES) return GAME_FN(int (*)(int), RVA_PLAYER_LIBRARY_TOTAL)(player);
    if (kind == REC_BONUS_ATAVI) return recBonusGameSquares(player, TERRAIN_ATAVI_VILLAGE);
    if (kind == REC_BONUS_UNITS) return GAME_FN(int (*)(int, const char *), RVA_COUNT_PLAYER_MONSTERS)(player, name);
    int w = G32(RVA_MAP_DEPTH), h = G32(RVA_MAP_H), temples = 0;
    for (int x = 0; x < w; x++)
        for (int y = 0; y < h; y++)
            temples += *(const signed char *)(squareRecordAt(x, y) + SQUARE_OWNER) == player &&
                       (shopSquareTerrainFlags(x, y) & TERRAIN_FLAG_TEMPLE);
    return temples;
}

static int recBonusFor(const RecBonus *b, int player, const char *name) {
    int n = b->kind == REC_BONUS_TERRAIN ? recBonusSquaresOf(player, b->slot) : recBonusCountOf(player, b->kind, name);
    if (b->cap != REC_BONUS_NO_CAP && n > b->cap) n = b->cap;
    return n > 0 ? b->amount * n : 0;
}

static int recBonusOfferOf(const unsigned char *record, int *cls, int *offer) {
    const unsigned char *list = tableAddress(TABLE_CLASS_RECRUITS), *terrains = gameBase + RVA_SPECIAL_LOCATION_RECRUITS;
    size_t at = (size_t)(record - list), atTerrain = (size_t)(record - terrains);
    if (record >= terrains && atTerrain < (size_t)SPECIAL_LOCATION_RECRUITS_MAX * CLASS_RECRUIT_SIZE && atTerrain % CLASS_RECRUIT_SIZE == 0) {
        *cls = REC_BONUS_TERRAIN_LIST, *offer = (int)(atTerrain / CLASS_RECRUIT_SIZE);
        return 1;
    }
    if (record < list || at >= (size_t)tableRecords(TABLE_CLASS_RECRUITS) * CLASS_RECRUITS_SIZE ||
        at % CLASS_RECRUITS_SIZE % CLASS_RECRUIT_SIZE)
        return 0;
    *cls = (int)(at / CLASS_RECRUITS_SIZE), *offer = (int)(at % CLASS_RECRUITS_SIZE / CLASS_RECRUIT_SIZE);
    return 1;
}

static int recBonusOfferCopy(int player, const unsigned char *record, unsigned char *copy) {
    int cls, offer;
    if (!recBonus.count || !recBonusOfferOf(record, &cls, &offer)) return 0;
    if (*(const int *)(record + RECRUIT_CHANCE) == -1) return 0;
    int any = 0, bonus = 0, flags = 0;
    for (int i = 0; i < recBonus.count; i++) {
        const RecBonus *b = &recBonus.list[i];
        if (b->cls != cls || b->offer != offer || b->kind == REC_BONUS_UNITS) continue;
        any = 1;
        flags |= REC_BONUS_WORDS[b->kind].flag;
        bonus += recBonusFor(b, player, NULL);
    }
    if (!any) return 0;
    memcpy(copy, record, CLASS_RECRUIT_SIZE);
    *(int *)(copy + RECRUIT_FLAGS) &= ~flags;
    *(int *)(copy + RECRUIT_CHANCE) += bonus;
    return 1;
}

static int recBonusUnitsCount(int player, const char *name) {
    int n = recBonusCountOf(player, REC_BONUS_UNITS, name);
    const unsigned char *rolled = recBonusRoll.rolled;
    if (!recBonusRoll.unitsHooked) return n;
    if (!rolled) return n;
    size_t at = (size_t)(name - (const char *)(rolled + RECRUIT_LIMITERS + 1));
    int slot = (int)(at / RECRUIT_LIMITER_SIZE), cls, offer;
    const RecBonus *b = name > (const char *)rolled && at % RECRUIT_LIMITER_SIZE == 0 && slot < RECRUIT_LIMITERS_MAX &&
                                recBonusOfferOf(recBonusRoll.record, &cls, &offer)
                            ? findRecBonus(cls, offer, REC_BONUS_UNITS, slot)
                            : NULL;
    if (b) return recBonusFor(b, player, name);
    int chance = *(const int *)(recBonusRoll.record + RECRUIT_CHANCE);
    return n * (1 + (chance >= 3) + (chance >= 9));
}

static void recBonusAfterRoll(int player, const unsigned char *record, const unsigned char *copy, int entryBefore) {
    int entry = PSLOT32(RVA_SHOP_LAST, player, PLAYER_BLOCK_SIZE);
    if (entry <= entryBefore || entry >= SHOP_OFFERS_MAX) return;
    PSLOT32(RVA_SHOP_OFFER_FLAGS + (size_t)entry * 4, player, PLAYER_BLOCK_SIZE) = *(const int *)(record + RECRUIT_FLAGS);
    if (*(const int *)(record + RECRUIT_CHANCE) < REC_BONUS_MESSAGE_BELOW && *(const int *)(copy + RECRUIT_CHANCE) >= REC_BONUS_MESSAGE_BELOW)
        ((int (*)(int))siteEntry(SITE_SHOP_OFFER_MESSAGE, GAME_PTR(RVA_SHOP_OFFER_MESSAGE)))(player);
}

// @platform-split rec_bonus_steps: Windows rewrites each lea's SIB byte, Mac each csel's first source
#ifndef __APPLE__
#define REC_BONUS_SIB_NO_INDEX 0x20
#define REC_BONUS_STEP_3(live) (unsigned char)(REC_BONUS_SIB_NO_INDEX | (((live) >> 3) & 7))
#define REC_BONUS_STEP_9(live) (unsigned char)(REC_BONUS_SIB_NO_INDEX | ((live) & 7))
#define REC_BONUS_STEP_BYTE   2
#define REC_BONUS_STEP_SIZE   1
#else
#define REC_BONUS_STEP_3(live) patchedWord(live, 0x1fu << 5, 31u << 5)
#define REC_BONUS_STEP_9(live) REC_BONUS_STEP_3(live)
#define REC_BONUS_STEP_BYTE   0
#define REC_BONUS_STEP_SIZE   4
#endif
static int installRecBonusUnitsHooks(void) {
    if (recBonusRoll.unitsTried) return recBonusRoll.unitsHooked;
    recBonusRoll.unitsTried = 1;
    if (!gameCodeMatches) {
        writeLog("hook_skipped", "site=shop_units_count reason=game_code_differs");
        return 0;
    }
    if (!installShopOfferHooks() ||
        !pointCustomPlaneCall(RVA_SHOP_UNITS_COUNT_CALL, RVA_COUNT_PLAYER_MONSTERS, (void *)recBonusUnitsCount, "shop_units_count"))
        return 0;
    unsigned char *steps[2] = {gameBase + RVA_SHOP_UNITS_STEP_3 + REC_BONUS_STEP_BYTE, gameBase + RVA_SHOP_UNITS_STEP_9 + REC_BONUS_STEP_BYTE};
#ifndef __APPLE__
    unsigned char live[2] = {steps[0][0], steps[1][0]};
#else
    uint32_t live[2];
    memcpy(&live[0], steps[0], 4);
    memcpy(&live[1], steps[1], 4);
#endif
    __typeof__(live[0]) patched[2] = {REC_BONUS_STEP_3(live[0]), REC_BONUS_STEP_9(live[1])};
    if (!writeGameCode(steps[0], &patched[0], REC_BONUS_STEP_SIZE)) {
        writeLog("hook_skipped", "site=shop_units_steps reason=code_unwritable");
        return 0;
    }
    if (!writeGameCode(steps[1], &patched[1], REC_BONUS_STEP_SIZE)) {
        writeGameCode(steps[0], &live[0], REC_BONUS_STEP_SIZE);
        writeLog("hook_skipped", "site=shop_units_steps reason=code_unwritable");
        return 0;
    }
    recBonusRoll.unitsHooked = 1;
    writeLog("rec_bonus_units_hooked", "ok=1");
    return 1;
}
