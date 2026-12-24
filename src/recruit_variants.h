// ---- Recruit variants: recvariant ------------------------------------------------------------------
#pragma once

#define RECRUIT_VARIANT_BACK_ID   500
#define RECRUIT_VARIANT_NEXT_ID   700
#define RECRUIT_MARK_ID           300
#define RECRUIT_VARIANT_BACK_TEXT "\xe2\x97\x84"
#define RECRUIT_VARIANT_NEXT_TEXT "\xe2\x96\xba"
#define RECRUIT_VARIANTS_CHUNK_VERSION 1
_Static_assert(RECRUIT_VARIANT_BACK_ID + SHOP_OFFERS_MAX <= RECRUIT_VARIANT_NEXT_ID && RECRUIT_VARIANT_NEXT_ID + SHOP_OFFERS_MAX <= 1000,
               "the arrows' ids are ones the screen ignores");

typedef struct {
    int player;
    unsigned offer, common;
    char monster[MONSTER_NAME_SIZE];
} RecruitOfferKey;

typedef struct {
    RecruitOfferKey offer;
    int order;
    unsigned gives;
    char variant[MONSTER_NAME_SIZE];
} RecruitPick;

static struct {
    RecruitPick *list;
    int count, capacity;
    struct { int set, player, entry, x, y; char variant[MONSTER_NAME_SIZE]; } buying;
    struct { int set, player, entry, x, y, monster, order; } toggled;
    struct { int set, x, y; } held;
} recruitPicks;

static int gameRecruitRandom(int n) { return GAME_FN(int (*)(int), RVA_RANDOM)(n); }
static int (*recruitVariantRandom)(int n) = gameRecruitRandom;

// ---- Picks ----------------------------------------------------------------------------------------
static int recruitVariantNamed(const MixedOffer *o, const char *name) {
    for (int i = 0; o && i < o->variantCount; i++)
        if (!strcmp(o->variants[i], name)) return i;
    return -1;
}

static RecruitOfferKey recruitKeyOf(int player, int entry, const MixedOffer *o) {
    RecruitOfferKey key = {.player = player};
    int monster = PSLOT32(RVA_SHOP_OFFERS + (size_t)entry * 4, player, PLAYER_BLOCK_SIZE);
    if (o) {
        key.offer = o->whole, key.common = o->common;
        snprintf(key.monster, sizeof key.monster, "%.*s", (int)sizeof key.monster - 1, mixedLeadName(o));
        return key;
    }
    if (monster >= 0 && monster < tableRecords(TABLE_MONSTER)) snprintf(key.monster, sizeof key.monster, "%.*s", (int)sizeof key.monster - 1, (const char *)monsterRecord(monster));
    key.offer = key.common = addMixedHash(2166136261u, key.monster, PSLOT32(RVA_SHOP_OFFER_COUNTS + (size_t)entry * 4, player, PLAYER_BLOCK_SIZE));
    return key;
}

static unsigned recruitVariantGives(const MixedOffer *o, int variant) { return addMixedGroupHash(2166136261u, o, variant + 1); }

static int recruitOfferReaches(int player, const MixedOffer *o) { return o->cls == REC_BONUS_TERRAIN_LIST || o->cls == PSLOT16(RVA_SLOT_CLASS, player, 2); }

static int recruitOfferKnown(int player, unsigned offer) {
    for (int i = 0; i < mixedRecruits.count; i++)
        if (mixedRecruits.list[i].whole == offer && recruitOfferReaches(player, &mixedRecruits.list[i])) return 1;
    return 0;
}

static int recruitPickFits(const RecruitPick *p, const RecruitOfferKey *key, const MixedOffer *o) {
    if (p->offer.player != key->player || _stricmp(p->offer.monster, key->monster)) return 0;
    int variant = p->variant[0] ? recruitVariantNamed(o, p->variant) : -1;
    if (p->offer.offer == key->offer) return p->variant[0] ? variant >= 0 : !o || !o->variantCount;
    return variant >= 0 && p->offer.common == key->common && recruitVariantGives(o, variant) == p->gives && !recruitOfferKnown(key->player, p->offer.offer);
}

static RecruitPick *addRecruitPick(void) {
    if (!growList((void **)&recruitPicks.list, &recruitPicks.capacity, recruitPicks.count + 1, sizeof *recruitPicks.list)) {
        writeLogWarning("recruit_pick_lost", "reason=out_of_memory");
        return NULL;
    }
    return &recruitPicks.list[recruitPicks.count++];
}

static const RecruitPick *findRecruitPick(const RecruitOfferKey *key, const MixedOffer *o) {
    for (int i = 0; i < recruitPicks.count; i++)
        if (recruitPicks.list[i].order < 0 && recruitPickFits(&recruitPicks.list[i], key, o)) return &recruitPicks.list[i];
    return NULL;
}

static int pickedRecruitVariant(int player, int entry, const MixedOffer *o) {
    if (!o || !o->variantCount) return -1;
    RecruitOfferKey key = recruitKeyOf(player, entry, o);
    const RecruitPick *p = findRecruitPick(&key, o);
    return p ? recruitVariantNamed(o, p->variant) : 0;
}

static void pickRecruitVariant(int player, int entry, const MixedOffer *o, int variant) {
    RecruitOfferKey key = recruitKeyOf(player, entry, o);
    for (int i = recruitPicks.count - 1; i >= 0; i--) {
        const RecruitPick *old = &recruitPicks.list[i];
        if (old->order < 0 && old->offer.player == player && (old->offer.offer == key.offer || (old->offer.common == key.common && !recruitOfferKnown(player, old->offer.offer))))
            recruitPicks.list[i] = recruitPicks.list[--recruitPicks.count];
    }
    RecruitPick *p = addRecruitPick();
    if (!p) return;
    *p = (RecruitPick){.offer = key, .order = -1, .gives = recruitVariantGives(o, variant)};
    snprintf(p->variant, sizeof p->variant, "%s", o->variants[variant]);
    writeLog("recruit_variant_picked", "player=%d entry=%d variant=%s", player, entry, p->variant);
}

static uintptr_t recruitScreenSp;

static int gameRecruitScreenPlace(int *x, int *y, int *latched) {
    if (!recruitScreenSp) return 0;
    *x = *(const int *)(recruitScreenSp + FRAME_RECRUIT_SCREEN_X), *y = *(const int *)(recruitScreenSp + FRAME_RECRUIT_SCREEN_Y);
    *latched = *(const int *)(recruitScreenSp + FRAME_RECRUIT_SCREEN_CLICK_LATCH);
    return 1;
}
static int (*recruitScreenPlace)(int *x, int *y, int *latched) = gameRecruitScreenPlace;
static uintptr_t gameRecruitWaitSp(void) { return siteCallerSp(SITE_RECRUIT_WAIT); }
static uintptr_t (*recruitWaitSp)(void) = gameRecruitWaitSp;

// ---- Auto-recruit orders ---------------------------------------------------------------------------
static short *recruitOrderField(int player, int order, int field) {
    if (field < 2) return &PSLOT16(RVA_AUTO_RECRUIT_SQUARES + (size_t)order * 4 + (size_t)field * 2, player, PLAYER_BLOCK_SIZE);
    return &PSLOT16(RVA_AUTO_RECRUIT_MONSTERS + (size_t)order * 2, player, PLAYER_BLOCK_SIZE);
}

static int recruitOrderAt(int player, int x, int y, int monster) {
    if (player < 0 || player >= PLAYER_SLOTS || x < 0 || y < 0 || monster <= 0) return -1;
    for (int i = 0; i < AUTO_RECRUIT_ORDERS_MAX; i++)
        if (*recruitOrderField(player, i, 0) == x && *recruitOrderField(player, i, 1) == y && *recruitOrderField(player, i, 2) == monster) return i;
    return -1;
}

static int recruitOrderStands(const RecruitPick *p) {
    int player = p->offer.player, monster = *recruitOrderField(player, p->order, 2);
    return (*recruitOrderField(player, p->order, 0) || *recruitOrderField(player, p->order, 1)) && monster > 0 &&
           monster < tableRecords(TABLE_MONSTER) && recordNameIs(monsterRecord(monster), MONSTER_NAME_SIZE, p->offer.monster);
}

static RecruitPick *findRecruitOrder(int player, int order) {
    for (int i = 0; order >= 0 && i < recruitPicks.count; i++) {
        RecruitPick *p = &recruitPicks.list[i];
        if (p->order == order && p->offer.player == player && recruitOrderStands(p)) return p;
    }
    return NULL;
}

static void dropRecruitOrders(int player, int order) {
    for (int i = recruitPicks.count - 1; i >= 0; i--) {
        const RecruitPick *p = &recruitPicks.list[i];
        if (p->order >= 0 && p->offer.player == player && (order >= 0 ? p->order == order : !recruitOrderStands(p)))
            recruitPicks.list[i] = recruitPicks.list[--recruitPicks.count];
    }
}

static int recruitOrderIsFor(const RecruitPick *p, int player, int entry, const MixedOffer *o) {
    RecruitOfferKey key = recruitKeyOf(player, entry, o);
    int picked = pickedRecruitVariant(player, entry, o);
    return recruitPickFits(p, &key, o) && !strcmp(p->variant, picked < 0 ? "" : o->variants[picked]);
}

static int recruitOrderMarks(int player, int entry) {
    int x, y, latched;
    if (!recruitPicks.count || !recruitScreenPlace(&x, &y, &latched)) return 1;
    const RecruitPick *p = findRecruitOrder(player, recruitOrderAt(player, x, y, PSLOT32(RVA_SHOP_OFFERS + (size_t)entry * 4, player, PLAYER_BLOCK_SIZE)));
    return !p || recruitOrderIsFor(p, player, entry, mixedOfferOfEntry(player, entry, 0));
}

static int recruitOrderNeedsOffer(int player, int entry) {
    int monster = PSLOT32(RVA_SHOP_OFFERS + (size_t)entry * 4, player, PLAYER_BLOCK_SIZE);
    if (monster < 0 || monster >= tableRecords(TABLE_MONSTER)) return 0;
    for (int i = 0; i < mixedRecruits.count; i++) {
        const MixedOffer *o = &mixedRecruits.list[i];
        if (o->mark && recruitOfferReaches(player, o) && recordNameIs(monsterRecord(monster), MONSTER_NAME_SIZE, mixedLeadName(o))) return 1;
    }
    return 0;
}

static void carriedOrderAgain(int player, int order);

static void linkRecruitOrder(int player, int order, int entry) {
    dropRecruitOrders(player, order);
    carriedOrderAgain(player, order);
    if (!recruitOrderNeedsOffer(player, entry)) return;
    const MixedOffer *o = mixedOfferOfEntry(player, entry, 0);
    int picked = pickedRecruitVariant(player, entry, o);
    RecruitPick *p = addRecruitPick();
    if (!p) return;
    *p = (RecruitPick){.offer = recruitKeyOf(player, entry, o), .order = order};
    if (picked >= 0) snprintf(p->variant, sizeof p->variant, "%s", o->variants[picked]), p->gives = recruitVariantGives(o, picked);
    writeLog("recruit_order_set", "player=%d order=%d entry=%d variant=%s", player, order, entry, p->variant);
}

static void settleRecruitToggle(void) {
    if (!recruitPicks.toggled.set) return;
    recruitPicks.toggled.set = 0;
    int player = recruitPicks.toggled.player, entry = recruitPicks.toggled.entry, x = recruitPicks.toggled.x, y = recruitPicks.toggled.y;
    int monster = recruitPicks.toggled.monster, before = recruitPicks.toggled.order, now = recruitOrderAt(player, x, y, monster);
    if (now >= 0 && before < 0) {
        linkRecruitOrder(player, now, entry);
        return;
    }
    if (now >= 0 || before < 0) return;
    const RecruitPick *p = NULL;
    for (int i = 0; i < recruitPicks.count && !p; i++)
        if (recruitPicks.list[i].order == before && recruitPicks.list[i].offer.player == player) p = &recruitPicks.list[i];
    if (!p || recruitOrderIsFor(p, player, entry, mixedOfferOfEntry(player, entry, 0))) {
        dropRecruitOrders(player, before);
        return;
    }
    *recruitOrderField(player, before, 0) = (short)x, *recruitOrderField(player, before, 1) = (short)y, *recruitOrderField(player, before, 2) = (short)monster;
    linkRecruitOrder(player, before, entry);
    GAME_FN(void (*)(int), RVA_NET_SEND_AUTO_RECRUIT)(player);
}

// ---- The buys --------------------------------------------------------------------------------------
static int recruitVariantOfBuy(int player, int entry, int x, int y, const MixedOffer *o) {
    int ordered = recruitPicks.buying.set && recruitPicks.buying.player == player && recruitPicks.buying.entry == entry && recruitPicks.buying.x == x && recruitPicks.buying.y == y;
    recruitPicks.buying.set = 0;
    return ordered ? recruitVariantNamed(o, recruitPicks.buying.variant) : pickedRecruitVariant(player, entry, o);
}

static int recruitVariantOfAi(const MixedOffer *o) { return o->variantCount > 1 ? recruitVariantRandom(o->variantCount) : o->variantCount - 1; }

static int carriedAutoOfferHook(int player, int offer, int x, int y);

static int gameRecruitOfferTest(int player, int entry, int x, int y) { return carriedAutoOfferHook(player, entry, x, y); }
static void gameRecruitPay(int player, int cost, int amount, int x, int y) { GAME_FN(void (*)(int, int, int, int, int), RVA_PAY_RESOURCE_AT)(player, cost, amount, x, y); }
static int (*nextRecruitOrderPlace)(int player, int x, int y);
static int gameRecruitPlace(int player, int x, int y) { return nextRecruitOrderPlace(player, x, y); }
static int gameRecruitLimited(int player, const char *name) { return GAME_FN(int (*)(int, int, int, const char *), RVA_COUNT_UNITS_NAMED)(player, -1, -1, name); }
static int gameRecruitBuy(int player, int entry, int x, int y) { return ((int (*)(int, int, int, int))siteEntry(SITE_RECRUIT_BUY, GAME_PTR(RVA_RECRUIT_BUY)))(player, entry, x, y); }
static struct {
    int (*test)(int player, int entry, int x, int y);
    void (*pay)(int player, int cost, int amount, int x, int y);
    int (*buy)(int player, int entry, int x, int y);
    int (*place)(int player, int x, int y);
    int (*limited)(int player, const char *name);
} recruitOrderCalls = {gameRecruitOfferTest, gameRecruitPay, gameRecruitBuy, gameRecruitPlace, gameRecruitLimited};

static int nextRecruitEntryOfOrder(const RecruitPick *p, int after, int *gone) {
    int player = p->offer.player, last = PSLOT32(RVA_SHOP_LAST, player, PLAYER_BLOCK_SIZE);
    for (int e = after + 1; e <= last && e < SHOP_OFFERS_MAX; e++) {
        if (PSLOT32(RVA_SHOP_OFFER_COUNTS + (size_t)e * 4, player, PLAYER_BLOCK_SIZE) < 1) continue;
        const MixedOffer *o = mixedOfferOfEntry(player, e, 0);
        RecruitOfferKey key = recruitKeyOf(player, e, o);
        if (recruitPickFits(p, &key, o)) return e;
        if (o && key.common == p->offer.common && !recruitOfferKnown(player, p->offer.offer)) *gone = 1;
    }
    return -1;
}

static int recruitOrderEntry(int player, int order) {
    const RecruitPick *p = findRecruitOrder(player, order);
    int gone;
    return p ? nextRecruitEntryOfOrder(p, -1, &gone) : -2;
}

static void logRecruitOrderWaits(const RecruitPick *p, int gone) {
    static int turn = -1, player = -1;
    static unsigned long long said;
    if (turn != (int)G32(RVA_TURN) || player != p->offer.player) turn = (int)G32(RVA_TURN), player = p->offer.player, said = 0;
    if (said >> p->order & 1) return;
    said |= 1ull << p->order;
    writeLog("recruit_order_waits", "reason=%s player=%d order=%d variant=%s", gone ? "variant_gone" : "not_on_offer", player, p->order, p->variant);
}

static int *recruitSquareFlags(int x, int y) { return &G32(RVA_SQUARE_FLAGS + ((size_t)x * MAP_COLUMN_SQUARES + (size_t)y) * SQUARE_SIZE); }

static int recruitOrderPlaceHook(int player, int x, int y) {
    int answer = recruitOrderCalls.place(player, x, y), linked = 0;
    for (int i = 0; answer && !linked && i < recruitPicks.count; i++) {
        const RecruitPick *p = &recruitPicks.list[i];
        linked = p->order >= 0 && p->offer.player == player && *recruitOrderField(player, p->order, 0) == x && *recruitOrderField(player, p->order, 1) == y;
    }
    if (!linked || !(*recruitSquareFlags(x, y) & SQUARE_FLAG_RECRUITED)) return answer;
    recruitPicks.held.set = 1, recruitPicks.held.x = x, recruitPicks.held.y = y;
    *recruitSquareFlags(x, y) &= ~SQUARE_FLAG_RECRUITED;
    return answer;
}

static int recruitOrderPlaceWrap(int player, int x, int y) {
    return siteCalledFrom(SITE_SQUARE_CITADEL, RVA_AUTO_RECRUIT_SITE_TEST_CALL) ? recruitOrderPlaceHook(player, x, y) : nextRecruitOrderPlace(player, x, y);
}

static void buyRecruitOrder(int player, int entry, int x, int y) {
    const char *limiter = (const char *)playerSlotAddress(RVA_SHOP_OFFER_LIMITS + (size_t)entry * SHOP_OFFER_TEXT_SIZE, player, PLAYER_BLOCK_SIZE);
    if (*limiter && recruitOrderCalls.limited(player, limiter) < PSLOT32(RVA_SHOP_OFFER_COUNTS + (size_t)entry * 4, player, PLAYER_BLOCK_SIZE))
        return;
    for (int c = 0; c < SHOP_COST_COUNT; c++)
        recruitOrderCalls.pay(player, c, -PSLOT32(RVA_SHOP_COSTS + ((size_t)entry * SHOP_COST_COUNT + (size_t)c) * 4, player, PLAYER_BLOCK_SIZE), x, y);
    recruitOrderCalls.buy(player, entry, x, y);
}

static int recruitOrderOfferHook(int player, int entry, int x, int y) {
    recruitPicks.buying.set = 0;
    if (recruitPicks.held.set) *recruitSquareFlags(recruitPicks.held.x, recruitPicks.held.y) |= SQUARE_FLAG_RECRUITED;
    recruitPicks.held.set = 0;
    int recruited = *recruitSquareFlags(x, y) & SQUARE_FLAG_RECRUITED, gone = 0, answer = 0;
    const RecruitPick *p = recruitPicks.count ? findRecruitOrder(player, recruitOrderAt(player, x, y, PSLOT32(RVA_SHOP_OFFERS + (size_t)entry * 4, player, PLAYER_BLOCK_SIZE))) : NULL;
    int own = p ? nextRecruitEntryOfOrder(p, -1, &gone) : entry;
    if (own < 0) logRecruitOrderWaits(p, gone);
    while (own >= 0) {
        int extra = PSLOT32(RVA_SHOP_OFFER_FLAGS + (size_t)own * 4, player, PLAYER_BLOCK_SIZE) & SHOP_FLAG_EXTRA;
        answer = recruited && !extra ? 0 : recruitOrderCalls.test(player, own, x, y);
        if (!p || answer > 0) break;
        own = nextRecruitEntryOfOrder(p, own, &gone);
    }
    if (!p || answer < 1) return answer;
    recruitPicks.buying.set = 1, recruitPicks.buying.player = player, recruitPicks.buying.entry = own, recruitPicks.buying.x = x, recruitPicks.buying.y = y;
    snprintf(recruitPicks.buying.variant, sizeof recruitPicks.buying.variant, "%s", p->variant);
    if (own == entry) return answer;
    buyRecruitOrder(player, own, x, y);
    recruitPicks.buying.set = 0;
    return 0;
}

static int installRecruitOrderTest(void) {
    static int state;
    if (!state)
        state = pointCustomPlaneCall(RVA_AUTO_RECRUIT_OFFER_TEST_CALL, RVA_SHOP_OFFER_AVAILABLE, (void *)recruitOrderOfferHook, "auto_recruit_offer_test") &&
                        insertWrap(SITE_SQUARE_CITADEL, (void *)recruitOrderPlaceWrap, (void **)&nextRecruitOrderPlace,
                                   (WrapPlace){.layer = WRAP_LAYER_OUTERMOST, .gated = GATE_NONE}, "coe5se_recruit_orders", NULL)
                    ? 1
                    : -1;
    return state > 0;
}

static u64 (*nextRecruitNewWorld)(u64);

static u64 recruitNewWorld(u64 mode) {
    recruitPicks.count = recruitPicks.buying.set = recruitPicks.toggled.set = recruitPicks.held.set = 0;
    return nextRecruitNewWorld(mode);
}
static int installRecruitNewWorld(void) { return wrapSite(SITE_PLAY_GAME_NEW_WORLD, (void *)recruitNewWorld, (void **)&nextRecruitNewWorld) != 0; }

// ---- The Recruit screen ----------------------------------------------------------------------------
static void drawRecruitArrows(int entry, float pricesEnd, float columns, const char *hover) {
    static const char *const TEXTS[2] = {RECRUIT_VARIANT_BACK_TEXT, RECRUIT_VARIANT_NEXT_TEXT};
    static const int IDS[2] = {RECRUIT_VARIANT_BACK_ID, RECRUIT_VARIANT_NEXT_ID};
    float step = *(const float *)GAME_PTR(RVA_UI_TEXT_SCALE) * RECRUIT_ROW_PRICE_STEP, widths[2];
    float from = (float)(int)(pricesEnd - step * (columns + 1)) + *(const float *)GAME_PTR(RVA_COLUMN_BASE), price = (float)(int)(pricesEnd - step * columns);
    for (int i = 0; i < 2; i++) widths[i] = fmaxf((float)mixedRowWidthOf(TEXTS[i]), 0);
    float gap = (price - from - widths[0] - widths[1]) / 3, x = from + gap;
    for (int i = 0; i < 2; i++) {
        columnX(x);
        textButtonAsIs(IDS[i] + entry, TEXTS[i]);
        tooltipAsIs(hover);
        x += widths[i] + gap;
    }
}

static int recruitScreenOpened(void) {
    int first = !recruitScreenSp;
    recruitScreenSp = recruitWaitSp();
    return first && recruitPicks.count > 0;
}

static void recruitVariantsBeforeWait(void) {
    recruitPicks.buying.set = 0;
    settleRecruitToggle();
    if (recruitPicks.count) dropRecruitOrders(G32(RVA_ACTIVE_PLAYER), -1);
}

static int recruitVariantsAfterWait(int id) {
    int player = G32(RVA_ACTIVE_PLAYER), x = -1, y = -1, latched = 0;
    if (id == 1) recruitScreenSp = 0;
    int next = id >= RECRUIT_VARIANT_NEXT_ID, arrow = id - (next ? RECRUIT_VARIANT_NEXT_ID : RECRUIT_VARIANT_BACK_ID);
    if (arrow >= 0 && arrow < SHOP_OFFERS_MAX) {
        const MixedOffer *o = mixedOfferOfEntry(player, arrow, 0);
        recruitScreenPlace(&x, &y, &latched);
        if (o && o->variantCount > 1 && latched && G32(RVA_MOUSE_BUTTONS) == 1)
            pickRecruitVariant(player, arrow, o, (pickedRecruitVariant(player, arrow, o) + (next ? 1 : o->variantCount - 1)) % o->variantCount);
        return 0;
    }
    int entry = id >= RECRUIT_MARK_ID ? id - RECRUIT_MARK_ID : id - RECRUIT_ROW_ID;
    if (entry < 0 || entry >= SHOP_OFFERS_MAX) return id;
    recruitScreenPlace(&x, &y, &latched);
    int monster = PSLOT32(RVA_SHOP_OFFERS + (size_t)entry * 4, player, PLAYER_BLOCK_SIZE);
    recruitPicks.toggled.set = 1, recruitPicks.toggled.player = player, recruitPicks.toggled.entry = entry, recruitPicks.toggled.x = x, recruitPicks.toggled.y = y;
    recruitPicks.toggled.monster = monster, recruitPicks.toggled.order = recruitOrderAt(player, x, y, monster);
    return id;
}

// ---- In saves: RVAR --------------------------------------------------------------------------------
static void addRecruitPicksChunk(SaveList *list) {
    int turn = saveTailPlayer >= 0, count = 0;
    if (turn && (netRoleNow() != NET_ROLE_CLIENT || !mixedRecruits.count)) return;
    for (int i = 0; i < recruitPicks.count; i++) count += !turn || recruitPicks.list[i].offer.player == saveTailPlayer;
    if (!turn && !count) return;
    SaveBuffer chunk = {0};
    saveBufferInt(&chunk, RECRUIT_VARIANTS_CHUNK_VERSION);
    saveBufferInt(&chunk, count);
    for (int i = 0; i < recruitPicks.count; i++) {
        const RecruitPick *p = &recruitPicks.list[i];
        if (turn && p->offer.player != saveTailPlayer) continue;
        saveBufferInt(&chunk, p->offer.player), saveBufferInt(&chunk, p->order), saveBufferInt(&chunk, (int)p->offer.offer), saveBufferInt(&chunk, (int)p->offer.common), saveBufferInt(&chunk, (int)p->gives);
        saveBufferString(&chunk, p->offer.monster), saveBufferString(&chunk, p->variant);
    }
    writeLog("recruit_picks_written", "file=%s picks=%d bytes=%zu", turn ? "turn" : "save", count, chunk.size);
    saveListAdd(list, SAVE_TAG_RVAR, &chunk);
}

static void useRecruitPicksChunk(const SaveChunk *chunk, SaveFile kind) {
    int turn = kind == SAVE_FILE_TURN, player = turn ? turnFileReadPlayer() : -1;
    if (turn && !chunk) return;
    if (turn && (netRoleNow() != NET_ROLE_HOST || player < 0)) {
        writeLogWarning("recruit_picks_read", "file=turn reason=not_the_host_read");
        return;
    }
    recruitPicks.buying.set = recruitPicks.toggled.set = 0;
    if (!turn) recruitPicks.count = 0;
    if (!chunk) return;
    SaveCursor c = {chunk->payload, chunk->payload + chunk->size, 0};
    int version = saveCursorInt(&c), count = saveCursorInt(&c), first = recruitPicks.count, skipped = 0;
    int bad = c.failed || version != RECRUIT_VARIANTS_CHUNK_VERSION || count < 0 || count > chunk->size / 22;
    for (int i = 0; i < count && !bad; i++) {
        RecruitPick p = {0};
        p.offer.player = saveCursorInt(&c), p.order = saveCursorInt(&c), p.offer.offer = (unsigned)saveCursorInt(&c), p.offer.common = (unsigned)saveCursorInt(&c), p.gives = (unsigned)saveCursorInt(&c);
        saveCursorString(&c, p.offer.monster, sizeof p.offer.monster), saveCursorString(&c, p.variant, sizeof p.variant);
        bad = c.failed;
        if (bad) break;
        if (p.offer.player < 0 || p.offer.player >= PLAYER_SLOTS || (turn && p.offer.player != player) || p.order < -1 || p.order >= AUTO_RECRUIT_ORDERS_MAX) {
            skipped++;
            continue;
        }
        RecruitPick *kept = addRecruitPick();
        if (kept) *kept = p;
    }
    if (bad) {
        recruitPicks.count = first;
        writeLogWarning("recruit_picks_read", "file=%s reason=bad_chunk version=%d", SAVE_FILE_NAMES[kind], version);
        return;
    }
    for (int i = first - 1; turn && i >= 0; i--) {
        if (recruitPicks.list[i].offer.player != player) continue;
        memmove(&recruitPicks.list[i], &recruitPicks.list[i + 1], (size_t)(recruitPicks.count - i - 1) * sizeof *recruitPicks.list);
        recruitPicks.count--;
    }
    writeLog("recruit_picks_read", "file=%s picks=%d skipped=%d player=%d", SAVE_FILE_NAMES[kind], count - skipped, skipped, player);
}
