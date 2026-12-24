#pragma once

#define BLESS_CARD_LINES    100
#define BLESS_CARD_FIRST_ID 1000
#define BLESS_LINE_TATTOO   (-1)

static struct {
    short lines[BLESS_CARD_LINES];
    int latched, windowLine;
    int tattooTitle;
} blessCard;

static int blessLookIcon(const BlessLook *l, int standard) {
    if (l->picture >= 0) {
        int sprite = traitPictureSprite(l->picture);
        return sprite < 0 ? standard : sprite;
    }
    return l->icon >= 0 ? l->icon : standard;
}

static int blessShownIcon(int player, int pool, int standard) { return blessLookIcon(blessLookPictured(player, pool), standard); }

static void startBlessCard(void) {
    blessCard.latched = 0;
    memset(blessCard.lines, 0, sizeof blessCard.lines);
}

static int blessCardOwner(void) {
    int owner = blessUnitOwner(blessScreenUnit());
    return owner >= 0 ? owner : G32(RVA_ACTIVE_PLAYER);
}

static int gameBlessCardLine(int icon, const char *format, const char *name) {
    if (!name) return GAME_FN(AbilityLineFn, RVA_ABILITY_LIST)(icon, format);
    blessCardLookup = 1;
    int drawn = GAME_FN(AbilityLineFn, RVA_ABILITY_LIST)(icon, "%s", name);
    blessCardLookup = 0;
    return drawn;
}
static int gameBlessCountsAs(int unit, int viewer) { return GAME_FN(int (*)(int, int), RVA_UNIT_COUNTS_AS_MONSTER)(unit, viewer); }
static int (*blessCardLine)(int icon, const char *format, const char *name) = gameBlessCardLine;
static int (*blessCountsAs)(int unit, int viewer) = gameBlessCountsAs;

static int drawBlessCardLine(int icon, const char *name, const char *format, int line) {
    int drawn = blessCardLine(icon, format, name);
    int at = G32(RVA_CARD_LINE_COUNT);
    blessCard.latched = 0;
    if (drawn && at >= 0 && at < BLESS_CARD_LINES) blessCard.lines[at] = (short)line;
    return drawn;
}

static int drawGameBlessCardLine(int pool, int icon, const char *format, int line) {
    int owner = blessCardOwner();
    return drawBlessCardLine(blessShownIcon(owner, pool, icon), blessShownName(owner, pool), format, line);
}

static int blessedCardLineHook(int icon, const char *format) { return drawGameBlessCardLine(BLESS_KIND_EL, icon, format, BLESS_KIND_EL + 1); }
static int darkBlessingCardLineHook(int icon, const char *format) { return drawGameBlessCardLine(BLESS_KIND_DARK, icon, format, BLESS_KIND_DARK + 1); }
static int magicTattooCardLineHook(int icon, const char *format) { return drawGameBlessCardLine(BLESS_POOL_TATTOO, icon, format, BLESS_LINE_TATTOO); }

static unsigned blessPoolCardLines(int monster, int unit) {
    BlessUnitMarks marks;
    readBlessMarks(&marks, monster, unit);
    unsigned count = 0;
    int owner = blessCardOwner();
    for (int i = 0; i < marks.count; i++) {
        int pool = marks.pools[i];
        if (!blessPools[pool].declared) continue;
        count += drawBlessCardLine(blessShownIcon(owner, pool, RES_ICON_BLESSED), blessShownName(owner, pool), NULL, pool + 1) != 0;
    }
    return count;
}

static unsigned blessPoolItemCardLines(int item) { return blessPoolCardLines(blessItemHolder(item), -1); }

static int blessCardShownMonster(void) {
    int unit = blessScreenUnit();
    return unit >= 0 ? blessCountsAs(unit, blessScreenViewer()) : -1;
}

static unsigned blessShownAsCardLines(void) {
    int shown = blessCardShownMonster();
    return shown >= 0 ? blessPoolCardLines(shown, -1) : 0;
}

static unsigned blessShownAsTraitListHook(int unit, int monster, unsigned long long flags, unsigned long long more) {
    startBlessCard();
    unsigned count = GAME_FN(TraitListFn, RVA_UNIT_TRAIT_LIST)(unit, monster, flags, more);
    return count + blessShownAsCardLines();
}

static int blessWindowLineNow(void) {
    if (!blessCard.latched) {
        int id = G32(RVA_HOVERED_ID);
        if (id < 0) id = -id;
        int at = id - BLESS_CARD_FIRST_ID;
        blessCard.windowLine = at >= 0 && at < BLESS_CARD_LINES ? blessCard.lines[at] : 0;
        blessCard.latched = 1;
        writeLog("bless_window_opened", "unit=%d line=%d id=%d", blessScreenUnit(), blessCard.windowLine, id);
    }
    return blessCard.windowLine;
}

static int blessWindowPoolNow(void) {
    int line = blessWindowLineNow();
    return line > BLESS_GAME_POOLS && blessPools && blessPools[line - 1].marked ? line - 1 : -1;
}

static int blessWindowLookPool(void) {
    int pool = blessWindowPoolNow(), line = blessWindowLineNow();
    return pool >= 0 ? pool : blessCard.tattooTitle ? BLESS_POOL_TATTOO : line == BLESS_KIND_DARK + 1 ? BLESS_KIND_DARK : BLESS_KIND_EL;
}

static void blessWindowTitleHook(const char *format) {
    blessCard.tattooTitle = format == (const char *)GAME_PTR(RVA_STR_MAGIC_EFFECTS);
    const char *name = blessShownName(blessCardOwner(), blessWindowLookPool());
    if (name) screenTitle(name);
    else GAME_FN(void (*)(const char *), RVA_SCREEN_TITLE)(format);
}

static const char *blessWindowSentence(void) {
    int pool = blessWindowLookPool();
    const char *descr = blessLookDescr(blessCardOwner(), pool);
    return pool >= BLESS_GAME_POOLS || descr[0] ? descr : NULL;
}

static void blessWindowSentenceHook(int id, const char *format) {
    const char *text = blessWindowSentence();
    if (!text) GAME_FN(void (*)(int, const char *), RVA_TEXT_BUTTON)(id, format);
    else if (text[0]) textButton(id, text);
}

static int installBlessCard(void) {
    return redirectBattleCall(RVA_UNIT_TRAIT_LIST_PREVIEW_CALL, RVA_UNIT_TRAIT_LIST, (void *)blessShownAsTraitListHook, "bless_card_shown_as") +
           redirectBattleCall(RVA_CARD_BLESSED_CALL, RVA_ABILITY_LIST, (void *)blessedCardLineHook, "bless_card_blessed") +
           redirectBattleCall(RVA_CARD_DARK_BLESSING_CALL, RVA_ABILITY_LIST, (void *)darkBlessingCardLineHook, "bless_card_dark_blessing") +
           redirectBattleCall(RVA_CARD_MAGIC_TATTOO_CALL, RVA_ABILITY_LIST, (void *)magicTattooCardLineHook, "bless_card_magic_tattoo") +
           redirectBattleCall(RVA_BLESS_WINDOW_TITLE_CALL, RVA_SCREEN_TITLE, (void *)blessWindowTitleHook, "bless_window_title") +
           redirectBattleCall(RVA_BLESS_WINDOW_SENTENCE_CALL, RVA_TEXT_BUTTON, (void *)blessWindowSentenceHook, "bless_window_sentence");
}

// ---- Lua: what the pool's, the mark's and a class's block set, from a script --------------------------------
enum { BLESS_SCRIPT_POOL, BLESS_SCRIPT_MARK, BLESS_SCRIPT_CLASS };
static const char *const BLESS_SCRIPT_CALLS[] = {"coe5.setBlessPoolDisplay", "coe5.setMonsterBlessPool", "coe5.setClassBlessedDisplay"};
typedef struct {
    char mod[64], target[BLESS_POOL_NAME_SIZE], pool[BLESS_POOL_NAME_SIZE];
    char cls[BLESS_POOL_NAME_SIZE];
    int kind, on, hasName, hasIcon, hasDescr;
    BlessLook look;
} BlessScriptLine;
static BlessScriptLine *blessScriptLines;
static int blessScriptLineCount, blessScriptLineCapacity;

static const char *applyBlessScriptLine(const BlessScriptLine *l) {
    if (!ensureBlessPools()) return "out_of_memory";
    if (l->kind == BLESS_SCRIPT_MARK) {
        int monster = monsterByName(l->target), pool = findBlessPool(l->pool);
        if (!monsterRecord(monster)) return "unknown_monster";
        if (!strcasecmp(l->pool, BLESS_TATTOO_NAME) || (pool >= 0 && pool < BLESS_GAME_POOLS)) return "game_pool";
        if (pool < 0 || !blessPools[pool].declared) return "unknown_pool";
        if (l->on) return addBlessMark(monster, pool);
        removeBlessMarks(monster, pool);
        return NULL;
    }
    int blessed = l->kind == BLESS_SCRIPT_CLASS;
    const char *className = blessed ? l->target : l->cls;
    int pool = blessed ? BLESS_KIND_EL : !strcasecmp(l->target, BLESS_TATTOO_NAME) ? BLESS_POOL_TATTOO : findBlessPool(l->target);
    if (pool != BLESS_POOL_TATTOO && (pool < 0 || !blessPools[pool].declared)) return "unknown_pool";
    BlessLook *look = pool == BLESS_POOL_TATTOO ? &blessTattooLook : &blessPools[pool].look;
    if (className[0]) {
        int cls = classByName(className);
        if (cls < 0 || cls > LAST_MOD_CLASS_SLOT) return "unknown_class";
        BlessClassPool *c = ensureBlessClassPool(cls, pool);
        if (!c) return "out_of_memory";
        look = &c->look;
    }
    if (l->hasName) snprintf(look->name, sizeof look->name, "%s", l->look.name);
    if (l->hasDescr) snprintf(look->descr, sizeof look->descr, "%s", l->look.descr);
    if (l->hasIcon) look->icon = l->look.icon, look->picture = l->look.picture;
    return NULL;
}

static void applyBlessScriptLines(void) {
    for (int i = 0; i < blessScriptLineCount; i++) {
        const BlessScriptLine *l = &blessScriptLines[i];
        const char *reason = applyBlessScriptLine(l);
        if (reason) refuseLuaCall(l->mod, BLESS_SCRIPT_CALLS[l->kind], reason, "target=%.63s pool=%.63s class=%.63s when=after_pass", l->target, l->pool, l->cls);
    }
}

static void dropScriptBlessLines(const char *mod) {
    int kept = 0;
    for (int i = 0; i < blessScriptLineCount; i++)
        if (strcmp(blessScriptLines[i].mod, mod)) blessScriptLines[kept++] = blessScriptLines[i];
    blessScriptLineCount = kept;
}

static int finishBlessScriptCall(lua_State *L, BlessScriptLine *l, const char *reason) {
    const char *mod = runningLuaMod();
    snprintf(l->mod, sizeof l->mod, "%.63s", mod ? mod : "?");
    if (!reason && !luaScriptsLoading) reason = "not_at_load";
    if (!reason && !growList((void **)&blessScriptLines, &blessScriptLineCapacity, blessScriptLineCount + 1, sizeof blessScriptLines[0])) reason = "out_of_memory";
    if (!reason) reason = applyBlessScriptLine(l);
    if (reason) {
        refuseLuaCall(mod, BLESS_SCRIPT_CALLS[l->kind], reason, "target=%.63s pool=%.63s class=%.63s", l->target, l->pool, l->cls);
        return lua_pushnil(L), 1;
    }
    blessScriptLines[blessScriptLineCount++] = *l;
    installBlessPools();
    if (l->kind == BLESS_SCRIPT_MARK) findBlessPoolsMarked();
    lua_pushboolean(L, 1);
    return 1;
}

static const char *readBlessScriptLook(lua_State *L, int index, BlessScriptLine *l, const char *name, const char *icon, const char *descr) {
    if (!lua_istable(L, index)) return "bad_value";
    const char *reason = NULL;
    resetBlessLook(&l->look);
    lua_getfield(L, index, name);
    if (lua_type(L, -1) == LUA_TSTRING) {
        size_t n = textDrawsNothing(lua_tostring(L, -1)) ? 0 : strlen(lua_tostring(L, -1));
        if (!n || n >= BLESS_POOL_NAME_SIZE) reason = n ? "name_too_long" : "no_name";
        else l->hasName = 1, snprintf(l->look.name, sizeof l->look.name, "%s", lua_tostring(L, -1));
    } else if (!lua_isnil(L, -1)) reason = "bad_value";
    lua_getfield(L, index, descr);
    if (!reason && lua_type(L, -1) == LUA_TSTRING) {
        if (strlen(lua_tostring(L, -1)) >= BLESS_DESCR_SIZE) reason = "text_too_long";
        else l->hasDescr = 1, snprintf(l->look.descr, sizeof l->look.descr, "%s", lua_tostring(L, -1));
    } else if (!reason && !lua_isnil(L, -1)) reason = "bad_value";
    lua_getfield(L, index, icon);
    if (!reason && lua_isinteger(L, -1)) {
        lua_Integer n = lua_tointeger(L, -1);
        if (n < 0 || n >= RES_TRS_SPRITES) reason = "bad_icon";
        else l->hasIcon = 1, l->look.icon = (int)n;
    } else if (!reason && lua_type(L, -1) == LUA_TSTRING) {
        char path[MAX_PATH];
        int m = modIndexByName(runningLuaMod());
        reason = m < 0 ? "bad_icon" : findModImage(modFolder(m), lua_tostring(L, -1), path, sizeof path);
        if (!reason && (l->look.picture = addTraitPicture(path)) < 0) reason = "too_many_pictures";
        if (!reason) l->hasIcon = 1;
    } else if (!reason && !lua_isnil(L, -1)) reason = "bad_icon";
    lua_pop(L, 3);
    if (!reason && !l->hasName && !l->hasIcon && !l->hasDescr) reason = "bad_value";
    return reason;
}

static const char *readBlessScriptName(lua_State *L, int index, char *out) {
    if (lua_type(L, index) != LUA_TSTRING) return "no_name";
    size_t n = textDrawsNothing(lua_tostring(L, index)) ? 0 : strlen(lua_tostring(L, index));
    if (!n || n >= BLESS_POOL_NAME_SIZE) return n ? "name_too_long" : "no_name";
    snprintf(out, BLESS_POOL_NAME_SIZE, "%s", lua_tostring(L, index));
    return NULL;
}

static int blessScriptClass(lua_State *L, int index) {
    if (lua_isinteger(L, index)) {
        lua_Integer n = lua_tointeger(L, index);
        return n >= 1 && n <= G32(RVA_CLASS_COUNT) && n < tableRecords(TABLE_CLASS) && n <= LAST_MOD_CLASS_SLOT ? (int)n : -1;
    }
    int cls = lua_type(L, index) == LUA_TSTRING ? classByName(lua_tostring(L, index)) : -1;
    return cls > LAST_MOD_CLASS_SLOT ? -1 : cls;
}

static int lSetBlessPool(lua_State *L) {
    BlessScriptLine l = {.kind = BLESS_SCRIPT_POOL};
    const char *reason = readBlessScriptName(L, 1, l.target);
    if (!reason) reason = readBlessScriptLook(L, 2, &l, "blessname", "icon", "descr");
    if (!reason && !lua_isnoneornil(L, 3)) {
        int cls = blessScriptClass(L, 3);
        if (cls >= 0) snprintf(l.cls, sizeof l.cls, "%.*s", BLESS_POOL_NAME_SIZE - 1, (const char *)(tableAddress(TABLE_CLASS) + (size_t)cls * CLASS_SIZE));
        if (!l.cls[0]) reason = "unknown_class";
    }
    return finishBlessScriptCall(L, &l, reason);
}

static int lSetClassBlessed(lua_State *L) {
    BlessScriptLine l = {.kind = BLESS_SCRIPT_CLASS};
    const char *reason = readBlessScriptName(L, 1, l.target);
    if (!reason) reason = readBlessScriptLook(L, 2, &l, "blessedrename", "blessedicon", "blesseddescr");
    return finishBlessScriptCall(L, &l, reason);
}

static int lSetMonsterBlessPool(lua_State *L) {
    BlessScriptLine l = {.kind = BLESS_SCRIPT_MARK, .on = lua_isnoneornil(L, 3) || lua_toboolean(L, 3)};
    const char *reason = readBlessScriptName(L, 2, l.pool);
    if (lua_isinteger(L, 1)) {
        const unsigned char *record = monsterRecord((int)lua_tointeger(L, 1));
        if (record && record[0]) snprintf(l.target, sizeof l.target, "%.*s", BLESS_POOL_NAME_SIZE - 1, (const char *)record);
        else if (!reason) reason = "unknown_monster";
    } else if (lua_type(L, 1) == LUA_TSTRING && strlen(lua_tostring(L, 1)) < sizeof l.target) snprintf(l.target, sizeof l.target, "%s", lua_tostring(L, 1));
    else if (!reason) reason = "unknown_monster";
    return finishBlessScriptCall(L, &l, reason);
}

static void pushBlessLook(lua_State *L, const BlessLook *look, const char *name, const char *descr, const char *icon) {
    if (look->name[0]) lua_pushstring(L, look->name), lua_setfield(L, -2, name);
    if (look->descr[0]) lua_pushstring(L, look->descr), lua_setfield(L, -2, descr);
    if (look->icon >= 0 || look->picture >= 0) lua_pushinteger(L, blessLookIcon(look, RES_ICON_BLESSED)), lua_setfield(L, -2, icon);
}

static int lBlessPool(lua_State *L) {
    const char *name = luaL_checkstring(L, 1);
    int tattoo = !strcasecmp(name, BLESS_TATTOO_NAME), pool = tattoo ? BLESS_POOL_TATTOO : findBlessPool(name);
    int cls = lua_isnoneornil(L, 2) ? 0 : blessScriptClass(L, 2);
    if (cls < 0 || (!tattoo && (pool < 0 || !blessPools[pool].declared))) return lua_pushnil(L), 1;
    const BlessClassPool *c = cls ? findBlessClassPool(cls, pool) : NULL;
    BlessLook look = *blessSharedLook(pool);
    if (c && c->look.name[0]) snprintf(look.name, sizeof look.name, "%s", c->look.name);
    if (c && c->look.descr[0]) snprintf(look.descr, sizeof look.descr, "%s", c->look.descr);
    if (c && (c->look.icon >= 0 || c->look.picture >= 0)) look.icon = c->look.icon, look.picture = c->look.picture;
    lua_newtable(L);
    lua_pushstring(L, tattoo ? BLESS_TATTOO_NAME : blessPools[pool].name), lua_setfield(L, -2, "name");
    pushBlessLook(L, &look, "blessname", "descr", "icon");
    if (tattoo) return 1;
    const BlessLine *lines = c && c->listed ? c->lines : blessPools[pool].lines;
    int count = c && c->listed ? c->lineCount : blessPools[pool].lineCount;
    lua_pushboolean(L, blessPools[pool].marked), lua_setfield(L, -2, "ownUnits");
    lua_newtable(L);
    for (int i = 0; i < count; i++) {
        const BlessLine *line = &lines[i];
        lua_newtable(L);
        lua_pushstring(L, BLESS_EFFECTS[line->effect].name), lua_setfield(L, -2, "effect");
        lua_pushinteger(L, line->chance), lua_setfield(L, -2, "chance");
        lua_pushinteger(L, line->amount), lua_setfield(L, -2, "amount");
        lua_pushinteger(L, line->cap), lua_setfield(L, -2, "cap");
        lua_rawseti(L, -2, i + 1);
    }
    lua_setfield(L, -2, "lines");
    return 1;
}

static int lBlessPoolAmount(lua_State *L) {
    lua_Integer player = luaL_checkinteger(L, 1);
    const char *name = luaL_checkstring(L, 2), *effect = luaL_checkstring(L, 3);
    const char *reason = gameCallArgProblem('p', player);
    int pool = findBlessPool(name), e = blessEffectNamed(effect, 0);
    if (e < 0) e = blessEffectNamed(effect, 1);
    if (!reason) reason = pool < 0 ? "unknown_pool" : e < 0 ? "unknown_effect" : NULL;
    if (reason) {
        refuseLuaCall(runningLuaMod(), "coe5.blessPoolAmount", reason, "player=%lld pool=%.63s effect=%.63s", (long long)player, name, effect);
        return lua_pushnil(L), 1;
    }
    int amount = 0;
    for (int i = 0; i < blessEntryCount; i++)
        if (blessEntries[i].player == player && blessEntries[i].pool == pool && blessEntries[i].effect == e) amount += blessEntries[i].amount;
    lua_pushinteger(L, amount);
    return 1;
}

static int lMonsterBlessPools(lua_State *L) {
    int monster = lua_isinteger(L, 1) ? (int)lua_tointeger(L, 1) : monsterByName(luaL_checkstring(L, 1));
    const short *marks = monsterRecord(monster) ? blessMarksOf(monster) : NULL;
    lua_newtable(L);
    for (int i = 0; marks && i < BLESS_MARKS_MAX && marks[i]; i++) lua_pushstring(L, blessPools[marks[i] - 1].name), lua_rawseti(L, -2, i + 1);
    return 1;
}

static int lClassBlessed(lua_State *L) {
    int cls = classByName(luaL_checkstring(L, 1));
    if (cls < 0 || cls > LAST_MOD_CLASS_SLOT) return lua_pushnil(L), 1;
    const BlessClassPool *c = findBlessClassPool(cls, BLESS_KIND_EL);
    lua_newtable(L);
    if (c) pushBlessLook(L, &c->look, "blessedrename", "blesseddescr", "blessedicon");
    return 1;
}
