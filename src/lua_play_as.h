#pragma once

static int lRunAiTurn(lua_State *L) {
    lua_Integer player = luaL_checkinteger(L, 1);
    const CallInfo *turn = luaObserving[SITE_HUMAN_TURN];
    const char *reason = isNetworkGame()                                     ? "network_game"
                         : !turn || !luaObservingAfter[SITE_HUMAN_TURN]      ? "outside_human_turn_end"
                         : player != (lua_Integer)(int)turn->args[0]         ? "not_this_turn"
#ifdef __APPLE__
                         : G8(RVA_RESIGN)                                    ? "resigning"
                                                                             : NULL;
#else
                         : G32(RVA_RESIGN)                                   ? "resigning"
                         : player != G32(RVA_ACTIVE_PLAYER)                  ? "not_this_turn"
                                                                             : NULL;
#endif
    LuaScript *s = luaScriptOf(L);
    if (reason) {
        refuseLuaCall(s ? s->mod : "?", "coe5.runAiTurn", reason, "player=%lld", (long long)player);
        lua_pushboolean(L, 0);
        return 1;
    }
    short controller = PSLOT16(RVA_SLOT_CONTROLLER, player, 2);
    PSLOT16(RVA_SLOT_CONTROLLER, player, 2) = CONTROLLER_AI;
#ifdef __APPLE__
    G8(RVA_TEST_GAME_FLAG) = 0;
#else
    G32(RVA_TEST_GAME_FLAG) = 0;
    G32(RVA_AI_PROGRESS_MODE) = 1;   // @platform-split ai_turn_flags: Mac holds RVA_AI_PROGRESS_MODE as a byte with the opposite value, not written there
#endif
    writeLog("ai_turn_run", "mod=%s player=%lld turn=%d", s ? s->mod : "?", (long long)player, G32(RVA_TURN));
    void (*move)(int) = (void (*)(int))siteEntry(SITE_AI_TURN, GAME_PTR(RVA_AI_MOVE));
    move((int)player);
    if (PSLOT16(RVA_SLOT_CONTROLLER, player, 2) == CONTROLLER_AI) PSLOT16(RVA_SLOT_CONTROLLER, player, 2) = controller;
    lua_pushboolean(L, 1);
    return 1;
}

// ---- Play as AI's buys: coe5.recruitScreen, and coe5.buyShopOffer on a human's Recruit screen -------

typedef struct {
    int player, x, y, ctrl, latch;
} RecruitScreen;

static int (*recruitScreenRead)(RecruitScreen *out);
static int keyDown(int code) { return code >= 0 && code < KEY_STATE_SIZE && G8(RVA_KEY_STATE + (size_t)code) != 0; }
static int recruitScreenFromFrame(RecruitScreen *out) {
    uintptr_t sp = luaApi->callerRsp(SITE_RECRUIT_WAIT);
    if (!sp) return 0;
    out->player = *(const int *)(sp + FRAME_RECRUIT_SCREEN_PLAYER);
    out->x = *(const int *)(sp + FRAME_RECRUIT_SCREEN_X);
    out->y = *(const int *)(sp + FRAME_RECRUIT_SCREEN_Y);
#ifdef __APPLE__
    if (*(const int *)(sp + FRAME_RECRUIT_SCREEN_LOCATION) < 0) out->x = out->y = -1;
    out->ctrl = (G8(RVA_KEY_CODE_LEFT_CTRL_SET) && keyDown(KEY_CODE_LEFT_CTRL)) || (G8(RVA_KEY_CODE_RIGHT_CTRL_SET) && keyDown(KEY_CODE_RIGHT_CTRL));
#else
    out->ctrl = keyDown(G16(RVA_KEY_CODE_LEFT_CTRL)) || keyDown(G16(RVA_KEY_CODE_RIGHT_CTRL));
#endif
    out->latch = *(const int *)(sp + FRAME_RECRUIT_SCREEN_CLICK_LATCH);
    return 1;
}

static int recruitScreenNow(RecruitScreen *out) {
    if (!recruitScreenRead) recruitScreenRead = recruitScreenFromFrame;
    if (!luaSiteDepth[SITE_RECRUIT_WAIT]) return 0;
    return recruitScreenRead(out);
}

static int lRecruitScreen(lua_State *L) {
    RecruitScreen r = {-1, -1, -1, 0, 0};
    const char *reason = !luaSiteDepth[SITE_RECRUIT_WAIT] ? "outside_recruit_wait"
                         : !recruitScreenNow(&r)          ? "no_frame"
                                                          : NULL;
    if (reason) {
        LuaScript *s = luaScriptOf(L);
        refuseLuaCall(s ? s->mod : "?", "coe5.recruitScreen", reason, "depth=%d", luaSiteDepth[SITE_RECRUIT_WAIT]);
        lua_pushnil(L);
        return 1;
    }
    lua_createtable(L, 0, 5);
    setIntField(L, "player", r.player);
    setIntField(L, "x", r.x);
    setIntField(L, "y", r.y);
    setBoolField(L, "ctrl", r.ctrl);
    setIntField(L, "latch", r.latch);
    return 1;
}

typedef struct {
    int (*resourceStock)(int player, int type);
    int (*resourceAvailable)(int player, int type, int x, int y);
    void (*updateSightAround)(int player, int x, int y);
    void (*resetSquareCache)(void);
} HumanBuyCalls;
static HumanBuyCalls humanBuyCalls;
#define SPAWN_SIGHT_RADIUS 3
#ifdef __APPLE__
static void updateSightAroundMac(int player, int x, int y) {
    updateSightHook(player, x - SPAWN_SIGHT_RADIUS, y - SPAWN_SIGHT_RADIUS, x + SPAWN_SIGHT_RADIUS, y + SPAWN_SIGHT_RADIUS);
}
#endif
// @platform-split recruit_iron_stock: Windows' Recruit screen asks RVA_RESOURCE_AVAILABLE for the iron, so its site answers here too; Mac's reads the player block
static int resourceStockOf(int player, int type) {
#ifndef __APPLE__
    if (type == 1) return resourceAvailableThroughSite(player, type, -1, -1);
#endif
    return GAME_FN(int (*)(int, int, int, int), RVA_RESOURCE_AVAILABLE)(player, type, -1, -1);
}
static const HumanBuyCalls *humanBuyGame(void) {
    if (!humanBuyCalls.resourceStock) {
        humanBuyCalls.resourceStock = resourceStockOf;
        humanBuyCalls.resourceAvailable = resourceAvailableThroughSite;
#ifdef __APPLE__
        humanBuyCalls.updateSightAround = updateSightAroundMac;
#else
        humanBuyCalls.updateSightAround = GAME_FN(void (*)(int, int, int), RVA_UPDATE_SIGHT_AROUND);
#endif
        humanBuyCalls.resetSquareCache = GAME_FN(void (*)(void), RVA_RESET_SQUARE_CACHE);
    }
    return &humanBuyCalls;
}

static void humanBuyAfter(int player, int x, int y) {
    const HumanBuyCalls *h = humanBuyGame();
    h->updateSightAround(player, x, y);
    h->resetSquareCache();
}

#define SHOP_COST_EXPENDABLE 16

static const char *humanBuyRefusal(const AiRecruitCalls *g, int player, int offer, int x, int y) {
    const HumanBuyCalls *h = humanBuyGame();
    int count = PSLOT32(RVA_SHOP_OFFER_COUNTS + (size_t)offer * 4, player, PLAYER_BLOCK_SIZE);
    int flags = PSLOT32(RVA_SHOP_OFFER_FLAGS + (size_t)offer * 4, player, PLAYER_BLOCK_SIZE);
    const int *costs = (const int *)playerSlotAddress(RVA_SHOP_COSTS + (size_t)offer * SHOP_COST_COUNT * 4, player, PLAYER_BLOCK_SIZE);
    int available = g->offerAvailable(player, offer, x, y);
    size_t square = ((size_t)x * MAP_COLUMN_SQUARES + (size_t)y) * SQUARE_SIZE;
    if ((G32(RVA_SQUARE_FLAGS + square) & SQUARE_FLAG_RECRUITED) && !(flags & SHOP_FLAG_EXTRA)) return "square_used";
    if (costs[0] > h->resourceStock(player, 0)) return "not_enough_gold";
    if (costs[1] > h->resourceStock(player, 1)) return "not_enough_iron";
    if (costs[SHOP_COST_EXPENDABLE] > h->resourceAvailable(player, SHOP_COST_EXPENDABLE, x, y)) return "not_enough_units";
    if (available < 0)
        return available == -1   ? "cannot_pay"
               : available == -6 ? "wrong_plane"
               : available == -7 ? "no_upgrade_units"
               : available == -3 ? "sold_out"
               : available == -5 ? "not_here"
                                 : "not_possible";
    if (count == -1)
        return bestShopItemReceiver(g, player, PSLOT32(RVA_SHOP_OFFERS + (size_t)offer * 4, player, PLAYER_BLOCK_SIZE), x, y) < 0 ? "no_receiver" : NULL;
    if (available == 1) return "too_few_to_upgrade";
    return NULL;
}

static int aiBuyHumanTurn(int *x, int *y, AiBuySquareRule *rule, AiBuyAfter *after) {
    RecruitScreen r;
    if (isNetworkGame() || !recruitScreenNow(&r)) return -1;
    if (r.player < 0 || r.player >= PLAYER_SLOTS || r.player != G32(RVA_ACTIVE_PLAYER)) return -1;
    if (PSLOT16(RVA_SLOT_CONTROLLER, r.player, 2) != CONTROLLER_HUMAN) return -1;
    *x = r.x, *y = r.y;
    *rule = humanBuyRefusal;
    *after = humanBuyAfter;
    return r.player;
}
