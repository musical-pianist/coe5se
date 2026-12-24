#pragma once

#define WALL_WORD_COVER 1
#define WALL_WORD_RANGE 2
#define WALL_WORD_BY_SCRIPT(bit) ((bit) << 2)
#define WALL_RITUAL_SELECTFX 930

static struct {
    unsigned char *bits;
    int size, count;
} wallWordMarks[2];
enum { WALL_WORD_MONSTER, WALL_WORD_ITEM };

static int wallWordsOn;

static int wallWordBit(int ability) {
    return ability == MONSTER_ABILITY_WALL_COVER ? WALL_WORD_COVER : ability == MONSTER_ABILITY_WALL_RANGE_BONUS ? WALL_WORD_RANGE : 0;
}

// ---- The marks ------------------------------------------------------------------------------------
static int wallWordBits(int kind, int record) {
    return record >= 0 && record < wallWordMarks[kind].size ? wallWordMarks[kind].bits[record] : 0;
}

static int setWallWordBits(int kind, int record, int bits) {
    int had = wallWordBits(kind, record);
    if (record < 0 || had == bits) return 1;
    if (record >= wallWordMarks[kind].size) {
        int size = tableRecords(kind == WALL_WORD_ITEM ? TABLE_ITEM : TABLE_MONSTER);
        if (record >= size) return 1;
        unsigned char *grown = realloc(wallWordMarks[kind].bits, (size_t)size);
        if (!grown) return 0;
        memset(grown + wallWordMarks[kind].size, 0, (size_t)(size - wallWordMarks[kind].size));
        wallWordMarks[kind].bits = grown;
        wallWordMarks[kind].size = size;
    }
    wallWordMarks[kind].bits[record] = (unsigned char)bits;
    wallWordMarks[kind].count += !had - !bits;
    return 1;
}

static void noteWallWordLine(const char *word, int ability, int mod, int level) {
    if (level != 2) return;
    int monster = G32(RVA_MONSTER_CURRENT), item = G32(RVA_ITEM_CURRENT), bit = wallWordBit(ability);
    int monsterBits = (wallWordBits(WALL_WORD_MONSTER, monster) & ~bit) | (itemStatMonsterPair(monster, ability) ? bit : 0);
    int itemBits = (wallWordBits(WALL_WORD_ITEM, item) & ~bit) | (itemStatPair(item, ability) ? bit : 0);
    int ok = setWallWordBits(WALL_WORD_MONSTER, monster, monsterBits);
    if (!setWallWordBits(WALL_WORD_ITEM, item, itemBits)) ok = 0;
    if (!ok) refuseC5mLine(word, spellModName(mod), "out_of_memory", "line=%d", G32(RVA_MOD_LINE));
}

static int copyMonsterWallWords(int source, int target) {
    return setWallWordBits(WALL_WORD_MONSTER, target, wallWordBits(WALL_WORD_MONSTER, source));
}
static int copyItemWallWords(int source, int target) {
    return setWallWordBits(WALL_WORD_ITEM, target, wallWordBits(WALL_WORD_ITEM, source));
}

static void clearMonsterWallWords(int monster) { setWallWordBits(WALL_WORD_MONSTER, monster, 0); }
static void clearItemWallWords(int item) { setWallWordBits(WALL_WORD_ITEM, item, 0); }

static void wallWordsBeforePass(int level) {
    if (level != 2) return;
    for (int kind = 0; kind < 2; kind++) {
        if (wallWordMarks[kind].size) memset(wallWordMarks[kind].bits, 0, (size_t)wallWordMarks[kind].size);
        wallWordMarks[kind].count = 0;
    }
}

// ---- A script's writes of the records -------------------------------------------------------------------
static void setWallWords(void);

static int markWallWordWrite(int kind, int index, int offset, const void *bytes, int width) {
    int item = kind == CONTENT_ITEM, pair[2];
    if ((!item && kind != CONTENT_MONSTER) || width != (int)sizeof pair) return 0;
    int at = offset - (item ? ITEM_ABILITIES : MONSTER_ABILITIES);
    if (at < 0 || at >= (item ? ITEM_ABILITY_PAIRS : MONSTER_ABILITY_PAIRS) * width) return 0;
    memcpy(pair, bytes, sizeof pair);
    int holder = item ? WALL_WORD_ITEM : WALL_WORD_MONSTER, bit = WALL_WORD_BY_SCRIPT(wallWordBit(pair[0]));
    if (!bit) return 0;
    if (!setWallWordBits(holder, index, (wallWordBits(holder, index) & ~bit) | (pair[1] ? bit : 0)))
        writeLogError("wall_word_write_unmarked", "reason=out_of_memory kind=%d index=%d", kind, index);
    return 1;
}

static void noteWallWordWrite(int kind, int index, int offset, const void *bytes, int width) {
    if (markWallWordWrite(kind, index, offset, bytes, width)) setWallWords();
}

static void noteWallWordWritesUndone(void) {
    const int script = WALL_WORD_BY_SCRIPT(WALL_WORD_COVER | WALL_WORD_RANGE);
    for (int kind = 0; kind < 2; kind++)
        for (int i = 0; wallWordMarks[kind].count && i < wallWordMarks[kind].size; i++)
            if (wallWordMarks[kind].bits[i] & script) setWallWordBits(kind, i, wallWordMarks[kind].bits[i] & ~script);
    for (int i = 0; i < contentWrites.count; i++) {
        const ContentWrite *w = &contentWrites.writes[i];
        markWallWordWrite(w->kind, w->index, w->offset, w->bytes, w->width);
    }
    setWallWords();
}

// ---- What counts ----------------------------------------------------------------------------------
static int wallWordKept(int unit, int ability) {
    if (unit < 0 || unit > G32(RVA_UNIT_COUNT)) return 0;
    int monster = (short)G16(RVA_UNIT_MONSTER + (size_t)unit * UNIT_SIZE), bit = wallWordBit(ability);
    if (monster < 0 || (wallWordBits(WALL_WORD_MONSTER, monster) & (bit | WALL_WORD_BY_SCRIPT(bit)))) return 0;
    return itemStatMonsterPair(monster, ability);
}

static int wallCellSecond(int x, int y) {
    return x < 0 || y < 0 || x >= G32(RVA_BATTLE_WIDTH) || y >= BATTLE_ROWS ? -1 : *(const int *)(battleCell(x, y) + BATTLE_CELL_SECOND);
}
static int wallUnitTotal(int unit, int ability) {
    return GAME_FN(UnitAbilityTotalFn, RVA_UNIT_ABILITY_TOTAL)(unit, ability, 1, NULL, 0, NULL);
}

static int isWallPieceCell(int x, int y) {
    int piece = wallCellSecond(x, y);
    return piece >= 0 && (wallUnitTotal(piece, MONSTER_ABILITY_WALL_COVER) > 0 || wallUnitTotal(piece, MONSTER_ABILITY_WALL_RANGE_BONUS) > 0);
}

static int wallWordOffWallSum(int x, int y, int ability, int *sum) {
    if (!wallWordsOn || !wallWordBit(ability)) return 0;
    int unit = GAME_FN(int (*)(int, int), RVA_BATTLE_UNIT_AT)(x, y), second = wallCellSecond(x, y);
    if (unit < 0 || isWallPieceCell(x, y)) return 0;
    *sum = wallWordKept(unit, ability) + (second >= 0 ? wallUnitTotal(second, ability) : 0);
    return 1;
}

// ---- The game's side ------------------------------------------------------------------------------
#ifndef __aarch64__
static int wallCellSumHook(int x, int y, int ability) {
    int sum;
    if (wallWordOffWallSum(x, y, ability, &sum)) return sum;
    return GAME_FN(int (*)(int, int, int), RVA_BATTLE_SQUARE_ABILITY)(x, y, ability);
}
#define WALL_WORD_TOGGLE CODE_TOGGLE_CALL_TO
static CodeToggle wallWordCalls[] = {
    {.owner = "wall_words", .rva = RVA_WALL_COVER_SUM_CALL},
    {.owner = "wall_words", .rva = RVA_WALL_RANGE_SUM_CALL},
};
static void *const WALL_WORD_HOOKS[] = {(void *)wallCellSumHook, (void *)wallCellSumHook};
#else
static int wallCellX, wallCellY;

// @platform-split wall_words: Mac hooks the two calls its inlined cell sum makes for the cell's first unit; Windows hooks the calls of the sum itself
static int wallCellUnitHook(int x, int y) {
    int unit = GAME_FN(int (*)(int, int), RVA_BATTLE_UNIT_AT)(x, y);
    wallCellX = x, wallCellY = y;
    return unit;
}

static int wallCellTotalHook(int unit, int ability, int add, char *out, int size, int *first) {
    if (!isWallPieceCell(wallCellX, wallCellY)) return wallWordKept(unit, ability);
    return GAME_FN(UnitAbilityTotalFn, RVA_UNIT_ABILITY_TOTAL)(unit, ability, add, out, size, first);
}
#define WALL_WORD_TOGGLE CODE_TOGGLE_BL_TO
static CodeToggle wallWordCalls[] = {
    {.owner = "wall_words", .rva = RVA_WALL_COVER_UNIT_CALL},
    {.owner = "wall_words", .rva = RVA_WALL_COVER_TOTAL_CALL},
    {.owner = "wall_words", .rva = RVA_WALL_RANGE_UNIT_CALL},
    {.owner = "wall_words", .rva = RVA_WALL_RANGE_TOTAL_CALL},
};
static void *const WALL_WORD_HOOKS[] = {(void *)wallCellUnitHook, (void *)wallCellTotalHook, (void *)wallCellUnitHook, (void *)wallCellTotalHook};
#endif
#define WALL_WORD_CALLS ((int)(sizeof wallWordCalls / sizeof wallWordCalls[0]))

static int makeWallWordStubs(void) {
#ifndef __aarch64__
    static unsigned char *page;
    if (!page && (page = allocNear(gameBase + RVA_TEXT_SECTION))) {
        buildRedirectCallStub(page, page, WALL_WORD_HOOKS[0], NULL);
        makePagesReadExecute(page, 0x1000);
    }
    for (int i = 0; i < WALL_WORD_CALLS; i++) wallWordCalls[i].to = page;
    return page != NULL;
#else
    for (int i = 0; i < WALL_WORD_CALLS; i++) {
        for (int j = 0; j < i && !wallWordCalls[i].to; j++)
            if (WALL_WORD_HOOKS[j] == WALL_WORD_HOOKS[i]) wallWordCalls[i].to = wallWordCalls[j].to;
        if (!wallWordCalls[i].to && !(wallWordCalls[i].to = newTrampoline(WALL_WORD_HOOKS[i]))) return 0;
    }
    return 1;
#endif
}

static int switchWallWords(int want) {
    if (want && !makeWallWordStubs()) {
        writeLogError("wall_words_refused", "reason=no_stub");
        return 0;
    }
    int done = 0;
    while (done < WALL_WORD_CALLS && !switchCodeToggle(&wallWordCalls[done], want)) done++;
    if (done == WALL_WORD_CALLS) return 1;
    while (done-- > 0) switchCodeToggle(&wallWordCalls[done], !want);
    return 0;
}

// ---- When the hooks are in ---------------------------------------------------------------------------
static int blessGivesWallWord(void) {
    for (int i = 0; i < blessEntryCount; i++)
        if (wallWordBit(BLESS_EFFECTS[blessEntries[i].effect].gameId)) return 1;
    return 0;
}

static int scriptGivesAbilities(void) {
    for (int i = 0; i < afflictionEffectCount; i++)
        if (afflictionEffects[i].stat == AFFLICTION_STAT_ABILITY) return 1;
    return 0;
}

static int ritualGivesWallWord(void) {
    for (int r = 0; r <= G32(RVA_RITUAL_COUNT) && r < ritualSlotCount(); r++) {
        const unsigned char *fx = GAME_PTR(ritualTableRva() + (size_t)r * RITUAL_SIZE + RITUAL_FX);
        for (int i = 0; i < RITUAL_FX_MAX && *(const int *)fx; i++, fx += RITUAL_FX_SIZE)
            if (*(const int *)fx == WALL_RITUAL_SELECTFX && wallWordBit((int)*(const long long *)(fx + RITUAL_FX_VALUE))) return 1;
    }
    return 0;
}

static int gameHoldsWallWord(void) {
    for (int u = 0; u <= G32(RVA_UNIT_COUNT) && u < UNIT_TABLE_MAX; u++)
        for (int i = 0; i < UNIT_TEMP_ABILITIES; i++) {
            int id = (short)G16(RVA_UNIT_TEMP_ABILITY_IDS + (size_t)u * UNIT_SIZE + (size_t)i * 2);
            if (!id) break;
            if (wallWordBit(id)) return 1;
        }
    for (int p = 0; p < playerSlotCount(); p++)
        if (blessTableValue(p, MONSTER_ABILITY_WALL_COVER) || blessTableValue(p, MONSTER_ABILITY_WALL_RANGE_BONUS)) return 1;
    return 0;
}

static const char *wallWordsSource(void) {
    return wallWordMarks[WALL_WORD_MONSTER].count || wallWordMarks[WALL_WORD_ITEM].count ? "record"
         : scriptGivesAbilities()                                                        ? "script"
         : blessGivesWallWord()                                                          ? "blessing"
         : ritualGivesWallWord()                                                         ? "ritual"
         : gameHoldsWallWord()                                                           ? "unit"
                                                                                         : NULL;
}

static int wallWordsClaimed;

static void setWallWords(void) {
    if (wallWordsClaimed != WALL_WORD_CALLS) return;
    const char *source = wallWordsSource();
    int want = source != NULL;
    if (want == wallWordsOn) return;
    if (switchWallWords(want)) wallWordsOn = want;
    writeResultLog(wallWordsOn == want, "wall_words_set", "on=%d calls=%d monsters=%d items=%d source=%s", wallWordsOn, WALL_WORD_CALLS,
                   wallWordMarks[WALL_WORD_MONSTER].count, wallWordMarks[WALL_WORD_ITEM].count, source ? source : "none");
}

static void wallWordsAfterPass(int level) {
    if (level == 2) setWallWords();
}

static void noteWallWordGiven(int ability) {
    if (!wallWordsOn && wallWordBit(ability)) setWallWords();
}

static void noteWallWordBlessings(void) {
    if (wallWordsOn || blessGivesWallWord()) setWallWords();
}

static void wallWordsInit(void) {
    wallWordsClaimed = 0;
    for (int i = 0; i < WALL_WORD_CALLS; i++) {
        wallWordCalls[i].kind = WALL_WORD_TOGGLE;
        wallWordsClaimed += prepareCodeToggle(&wallWordCalls[i]);
    }
    writeResultLog(wallWordsClaimed == WALL_WORD_CALLS, "wall_words_installed", "calls=%d of %d", wallWordsClaimed, WALL_WORD_CALLS);
}
