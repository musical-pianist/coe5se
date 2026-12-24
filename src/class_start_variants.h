// ---- variantcom and variantunit: several starting commanders for a class -------------------------
#pragma once

#define CLASS_VARIANTS_TARGET 32
#define VARIANT_SWAPS_TARGET  CLASS_START_UNITS_MAX
#define GAME_VARIANTS         4
#define VARIANT_NAME_SIZE     (MONSTER_NAME_SIZE + 3)

typedef struct {
    char from[VARIANT_NAME_SIZE], to[VARIANT_NAME_SIZE];
    int mod, line, intoLine;
} VariantSwap;

typedef struct {
    char name[VARIANT_NAME_SIZE];
    int mod, line;
    VariantSwap swaps[VARIANT_SWAPS_TARGET];
    int swapCount;
} ClassVariant;

typedef struct {
    ClassVariant *variants;
    int count;
    int open;
} ClassVariantList;

static ClassVariantList classVariantLists[LAST_MOD_CLASS_SLOT + 1];

static struct {
    int open;
    int joined;
    int cls, variant;
    VariantSwap swap;
} openVariantunit;
static VariantSwap *loneVariantunits;
static int loneVariantunitCount, loneVariantunitCapacity;
static int startVariantsHooked;
static int startSwapsHooked;
static const ClassVariant *startVariantPicked;
static int startVariantClass;

static int gameStartVariantRandom(int n) { return GAME_FN(int (*)(int), RVA_RANDOM)(n); }
static int (*startVariantRandom)(int n) = gameStartVariantRandom;
typedef int (*PopulateCommanderFn)(const char *name, int player, int x, int y, const char *commanderName);
typedef void (*StartUnitPickFn)(const char *line, int *monster, int *count);
static int gameStartFindMonster(const char *name, int random) { return GAME_FN(int (*)(const char *, int), RVA_FIND_MONSTER)(name, random); }
static int (*startFindMonster)(const char *name, int random) = gameStartFindMonster;
static StartUnitPickFn startUnitPick;
static PopulateCommanderFn startPopulateCommander;

// ---- Reading the lines ----------------------------------------------------------------------------
static void variantcomLine(const char *args, int mod, int level) {
    if (level != 2) return;
    int cls = classWordClass("variantcom", mod);
    if (cls < 0) return;
    const char *p = args, *why = NULL;
    char name[VARIANT_NAME_SIZE + 1];
    int len = readSpellQuoted(&p, name, sizeof name);
    ClassVariantList *l = &classVariantLists[cls];
    l->open = 0;
    if (len <= 0 || len >= VARIANT_NAME_SIZE || !isLineEnd(p)) why = "bad_value";
    else if (!startVariantsHooked) why = "site_unavailable";
    else if (l->count >= CLASS_VARIANTS_TARGET) why = "too_many";
    else if (!l->variants && !(l->variants = calloc(CLASS_VARIANTS_TARGET, sizeof *l->variants))) why = "out_of_memory";
    if (why) {
        refuseC5mLine("variantcom", spellModName(mod), why, "line=%d class=%d text=%.60s", G32(RVA_MOD_LINE), cls, args);
        return;
    }
    ClassVariant *v = &l->variants[l->count++];
    memset(v, 0, sizeof *v);
    snprintf(v->name, sizeof v->name, "%.50s", name);
    v->mod = mod, v->line = G32(RVA_MOD_LINE);
    l->open = l->count;
}

static void closeVariantunit(void) {
    if (openVariantunit.open && !openVariantunit.joined &&
        growList((void **)&loneVariantunits, &loneVariantunitCapacity, loneVariantunitCount + 1, sizeof *loneVariantunits))
        loneVariantunits[loneVariantunitCount++] = openVariantunit.swap;
    openVariantunit.open = 0;
}

static void variantunitLineHook(const char *line, size_t len, int level) {
    if (level == 2 && openVariantunit.open && !spellWordIs(line, len, "variantinto")) closeVariantunit();
}

static VariantSwap *findVariantSwap(ClassVariant *v, const char *from) {
    for (int i = 0; i < v->swapCount; i++)
        if (!_stricmp(v->swaps[i].from, from)) return &v->swaps[i];
    return NULL;
}

static void variantunitLine(const char *args, int mod, int level) {
    if (level != 2) return;
    int cls = classWordClass("variantunit", mod);
    if (cls < 0) return;
    const char *p = args, *why = NULL;
    char from[VARIANT_NAME_SIZE + 1];
    ClassVariantList *l = &classVariantLists[cls];
    ClassVariant *v = l->open ? &l->variants[l->open - 1] : NULL;
    int len = readSpellQuoted(&p, from, sizeof from);
    skipSpaces(&p);
    if (!v || v->mod != mod) why = "no_variant";
    else if (len > 0 && *p == '"') why = "use_variantinto";
    else if (len <= 0 || len >= VARIANT_NAME_SIZE || !isLineEnd(p)) why = "bad_value";
    else if (!startSwapsHooked) why = "site_unavailable";
    else if (v->swapCount >= VARIANT_SWAPS_TARGET && !findVariantSwap(v, from)) why = "too_many";
    if (why) {
        refuseC5mLine("variantunit", spellModName(mod), why, "line=%d class=%d text=%.60s", G32(RVA_MOD_LINE), cls, args);
        return;
    }
    memset(&openVariantunit, 0, sizeof openVariantunit);
    openVariantunit.open = 1, openVariantunit.cls = cls, openVariantunit.variant = l->open - 1;
    snprintf(openVariantunit.swap.from, sizeof openVariantunit.swap.from, "%.50s", from);
    openVariantunit.swap.mod = mod, openVariantunit.swap.line = G32(RVA_MOD_LINE);
}

static void variantintoLine(const char *args, int mod, int level) {
    if (level != 2) return;
    int cls = classWordClass("variantinto", mod);
    if (cls < 0) return;
    const char *p = args, *why = NULL;
    char to[VARIANT_NAME_SIZE + 1];
    int len = readSpellQuoted(&p, to, sizeof to);
    if (!openVariantunit.open || openVariantunit.cls != cls || openVariantunit.swap.mod != mod) why = "no_variantunit";
    else if (len <= 0 || len >= VARIANT_NAME_SIZE || !isLineEnd(p)) why = "bad_value";
    if (why) {
        refuseC5mLine("variantinto", spellModName(mod), why, "line=%d class=%d text=%.60s", G32(RVA_MOD_LINE), cls, args);
        return;
    }
    ClassVariant *v = &classVariantLists[cls].variants[openVariantunit.variant];
    VariantSwap *s = findVariantSwap(v, openVariantunit.swap.from);
    if (!s) s = &v->swaps[v->swapCount++];
    *s = openVariantunit.swap;
    snprintf(s->to, sizeof s->to, "%.50s", to);
    s->intoLine = G32(RVA_MOD_LINE);
    openVariantunit.joined = 1;
}

static void classVariantsLineHook(const char *line, size_t len, int level) {
    if (level != 2 || !spellWordIs(line, len, "clearstartunits")) return;
    int cls = G32(RVA_CLASS_CURRENT);
    if (cls < 0 || cls > LAST_MOD_CLASS_SLOT || !classVariantLists[cls].count) return;
    writeLog("start_variants_cleared", "class=%d variants=%d", cls, classVariantLists[cls].count);
    classVariantLists[cls].count = classVariantLists[cls].open = 0;
}

static void classVariantsBeforePass(int level) {
    if (level != 2) return;
    for (int c = 0; c <= LAST_MOD_CLASS_SLOT; c++) classVariantLists[c].count = classVariantLists[c].open = 0;
    openVariantunit.open = loneVariantunitCount = 0;
    startVariantPicked = NULL;
}

static void dropUnknownVariantSwaps(ClassVariant *v) {
    int kept = 0;
    for (int i = 0; i < v->swapCount; i++) {
        const VariantSwap *s = &v->swaps[i];
        int noFrom = monsterByName(s->from) < 0, noTo = monsterByName(s->to) < 0;
        if (noFrom) refuseC5mLine("variantunit", spellModName(s->mod), "unknown_monster", "line=%d monster=%s", s->line, s->from);
        if (noTo) refuseC5mLine("variantinto", spellModName(s->mod), "unknown_monster", "line=%d monster=%s", s->intoLine, s->to);
        if (!noFrom && !noTo) v->swaps[kept++] = *s;
    }
    v->swapCount = kept;
}

static void classVariantsAfterPass(int level) {
    if (level != 2) return;
    closeVariantunit();
    for (int i = 0; i < loneVariantunitCount; i++)
        refuseC5mLine("variantunit", spellModName(loneVariantunits[i].mod), "no_variantinto", "line=%d monster=%s", loneVariantunits[i].line, loneVariantunits[i].from);
    loneVariantunitCount = 0;
    for (int c = 0; c <= LAST_MOD_CLASS_SLOT; c++) {
        ClassVariantList *l = &classVariantLists[c];
        if (!l->count) continue;
        int kept = 0, swaps = 0;
        for (int i = 0; i < l->count; i++) {
            const ClassVariant *v = &l->variants[i];
            if (monsterByName(v->name) >= 0) {
                if (kept != i) l->variants[kept] = *v;
                dropUnknownVariantSwaps(&l->variants[kept]);
                swaps += l->variants[kept++].swapCount;
            } else refuseC5mLine("variantcom", spellModName(v->mod), "unknown_monster", "line=%d monster=%s", v->line, v->name);
        }
        l->count = kept, l->open = 0;
        writeLog("start_variants_set", "class=%d variants=%d swaps=%d", c, kept, swaps);
    }
}

// ---- A new game ------------------------------------------------------------------------------------
static int ownVariantCount(int cls) { return cls == CLASS_NUMBER_WARLOCK || cls == CLASS_NUMBER_KOBOLD_KING ? GAME_VARIANTS : 1; }

static const ClassVariant *rollStartVariant(int player) {
    if (player < 0 || player >= PLAYER_SLOTS) return NULL;
    int cls = PSLOT16(RVA_SLOT_CLASS, player, 2);
    if (cls < 0 || cls > LAST_MOD_CLASS_SLOT || !classVariantLists[cls].count) return NULL;
    const ClassVariantList *l = &classVariantLists[cls];
    int own = ownVariantCount(cls), roll = startVariantRandom(own + l->count);
    const ClassVariant *v = roll >= own && roll < own + l->count ? &l->variants[roll - own] : NULL;
    writeLog("start_variant_rolled", "player=%d class=%d roll=%d of=%d monster=%s", player, cls, roll, own + l->count,
             v ? v->name : own > 1 ? "by_gem" : "setmaincom");
    return v;
}

static int startLeaderHook(const char *name, int player, int x, int y, const char *commanderName) {
    const ClassVariant *v = startVariantPicked = rollStartVariant(player);
    if (v) startVariantClass = PSLOT16(RVA_SLOT_CLASS, player, 2);
    return startPopulateCommander(v ? v->name : name, player, x, y, commanderName);
}

static int variantNameIs(const char *name, int monster) {
    if (name[1] == ':' || (name[1] && name[2] == ':')) return monsterByName(name) == monster;
    const unsigned char *record = monsterRecord(monster);
    return record && recordNameIs(record, MONSTER_NAME_SIZE, name);
}

static void swapStartUnit(const char *line, int *monster) {
    const ClassVariant *v = startVariantPicked;
    if (!v || !v->swapCount || *monster < 0) return;
    const char *army = (const char *)tableAddress(TABLE_CLASS) + (size_t)startVariantClass * CLASS_SIZE + CLASS_START_UNITS;
    if (line < army || line >= army + CLASS_START_UNITS_MAX * CLASS_START_UNIT_SIZE) return;
    if (!_stricmp(line + strspn(line, "0123456789 "), "random totem")) return;
    for (int i = 0; i < v->swapCount; i++) {
        if (!variantNameIs(v->swaps[i].from, *monster)) continue;
        int to = startFindMonster(v->swaps[i].to, 0);
        writeLog("start_variant_swapped", "class=%d variant=%s line=%s from=%d to=%d", startVariantClass, v->name, line, *monster, to);
        if (to >= 0) *monster = to;
        return;
    }
}

static void startUnitPickHook(const char *line, int *monster, int *count) {
    startUnitPick(line, monster, count);
    swapStartUnit(line, monster);
}

#ifndef __APPLE__
#define START_VARIANTS_STUB_SIZE 0x20
static int pointStartVariantCall(unsigned int callRva, unsigned int targetRva, void *hook, const char *name, int index) {
    static unsigned char *stubs;
    if (!stubs) {
        if (!(stubs = allocNear(gameBase + RVA_TEXT_SECTION))) {
            writeLog("hook_skipped", "site=%s reason=no_near_page", name);
            return 0;
        }
        makePagesReadExecute(stubs, 0x1000);
    }
    return redirectCall(callRva, targetRva, stubs + START_VARIANTS_STUB_SIZE * index, hook, name, NULL);
}
#else
static int pointStartVariantCall(unsigned int callRva, unsigned int targetRva, void *hook, const char *name, int index) {
    (void)index;
    if (blTarget(gameBase + callRva) != gameBase + targetRva) {
        writeLog("hook_skipped", "site=%s reason=not_the_expected_call va=0x%llx", name, callRva + 0x100000000ULL);
        return 0;
    }
    unsigned char *trampoline = newTrampoline(hook);
    uint32_t word = trampoline ? blTo(gameBase + callRva, trampoline) : 0;
    if (trampoline && writeGameCode(gameBase + callRva, &word, 4)) return 1;
    writeLog("hook_skipped", "site=%s reason=%s", name, trampoline ? "code_unwritable" : "no_padding");
    return 0;
}
#endif

#ifdef __APPLE__
#define START_PICK_CALLS 2
#define START_LEADER_CALLS 3
#else
#define START_LEADER_CALLS 1
#define START_PICK_CALLS 1
#endif

static void startVariantsInit(void) {
    startPopulateCommander = GAME_FN(PopulateCommanderFn, RVA_POPULATE_COMMANDER);
    startUnitPick = GAME_FN(StartUnitPickFn, RVA_START_UNIT_PICK);
    int words = apiAddModCommand("variantcom", variantcomLine) + apiAddModCommand("variantunit", variantunitLine) + apiAddModCommand("variantinto", variantintoLine);
    if (!gameBuild) {
        writeLogError("start_variants_installed", "ok=0 of %d words=%d reason=unknown_game_build", START_LEADER_CALLS + START_PICK_CALLS, words);
        return;
    }
    int leaders = pointStartVariantCall(RVA_PLACE_PLAYER_LEADER_CALL, RVA_POPULATE_COMMANDER, (void *)startLeaderHook, "start_leader", 0);
    int picks = pointStartVariantCall(RVA_PLACE_PLAYER_START_PICK_CALL, RVA_START_UNIT_PICK, (void *)startUnitPickHook, "start_unit_pick", 1);
#ifdef __APPLE__
    leaders += pointStartVariantCall(RVA_PLACE_PLAYER_LEADER_CALL_2, RVA_POPULATE_COMMANDER, (void *)startLeaderHook, "start_leader_2", 3);
    leaders += pointStartVariantCall(RVA_PLACE_PLAYER_LEADER_CALL_3, RVA_POPULATE_COMMANDER, (void *)startLeaderHook, "start_leader_3", 4);
    picks += pointStartVariantCall(RVA_PLACE_PLAYER_START_PICK_CALL_2, RVA_START_UNIT_PICK, (void *)startUnitPickHook, "start_unit_pick_2", 2);
#endif
    startVariantsHooked = leaders == START_LEADER_CALLS;
    startSwapsHooked = picks == START_PICK_CALLS;
    writeInstallLog("start_variants_installed", leaders + picks, START_LEADER_CALLS + START_PICK_CALLS);
}
