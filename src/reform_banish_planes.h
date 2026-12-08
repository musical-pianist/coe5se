#pragma once

#define REFORM_BANISH_PLACEHOLDER 3000000
#define REFORM_BANISH_NO_PLANE    (-2)
#define ELYSIUM_PLANE             0
#define TERRAIN_NORMAL_LOCATION   (-69)
#define REFORM_OWNER_INDEPENDENTS 24
#define CURE_HALF_RESISTANCES     0x100200

typedef struct {
    int item, record, banish;
    int slot;
    int vanilla;
    int plane;
    int wroteKeep, line;
    char name[PLANE_NAME_SIZE], mod[MOD_NAME_MAX];
} ReformBanishRef;

static ReformBanishRef *reformBanishRefs;
static int reformBanishRefCount, reformBanishRefCapacity;
static int reformBanishLive[2];
static int reformBanishElysium[2];

static int *reformBanishPairs(int item, int record, int *count) {
    if (item) {
        if (record < 0 || record >= tableRecords(TABLE_ITEM)) return NULL;
        *count = ITEM_ABILITY_PAIRS;
        return (int *)(tableAddress(TABLE_ITEM) + (size_t)record * ITEM_SIZE + ITEM_ABILITIES);
    }
    unsigned char *r = monsterRecord(record);
    if (!r) return NULL;
    *count = MONSTER_ABILITY_PAIRS;
    return (int *)(r + MONSTER_ABILITIES);
}

static int reformBanishPairValue(const int *pairs, int count, int ability) {
    for (int i = 0; i < count && pairs[2 * i]; i++)
        if (pairs[2 * i] == ability) return pairs[2 * i + 1];
    return 0;
}

static int reformBanishAbility(const ReformBanishRef *r) { return r->banish ? ABILITY_BANISH_PLANE : ABILITY_HOMEPLANE; }

// ---- Hooks ---------------------------------------------------------------------------------------
static int reformBanishUnitPlane(int unit) {
    if (unit < 0) return -1;
    return GAME_FN(int (*)(int, int), RVA_PLANE_AT)(G32(RVA_UNIT_X + (size_t)unit * UNIT_SIZE), G32(RVA_UNIT_X + 4 + (size_t)unit * UNIT_SIZE));
}

static int reformBanishPlaneOf(int item, int record, int banish);
static int unitWordPlane(int unit, int banish, int total);

typedef int (*BanishableFn)(int unit, int weapon, int attacker);
static BanishableFn nextReformBanishBanishable;
static int reformBanishBanishableHook(int unit, int weapon, int attacker) {
    int answer = nextReformBanishBanishable(unit, weapon, attacker);
    if (answer <= 0 || !reformBanishLive[1]) return answer;
    int plane = unitWordPlane(unit, 1, unitAbilityTotal(unit, ABILITY_BANISH_PLANE, 0));
    return plane >= 0 && reformBanishUnitPlane(unit) == plane ? 0 : answer;
}

typedef int (*DestinationFn)(int unit, int weapon, int attacker, int *x, int *y);
static DestinationFn nextReformBanishDestination;
static int reformBanishDestinationHook(int unit, int weapon, int attacker, int *x, int *y) {
    int plane = nextReformBanishDestination(unit, weapon, attacker, x, y);
    if (!reformBanishElysium[1] || banishGameChoice.named || plane != banishGameChoice.plane) return plane;
    if (unitAbilityTotal(unit, ABILITY_BANISH_PLANE, 0) > 0 || unitWordPlane(unit, 1, 0) != ELYSIUM_PLANE) return plane;
    drawBanishSquare(ELYSIUM_PLANE, x, y);
    writeLog("banishplane_elysium", "unit=%d x=%d y=%d", unit, *x, *y);
    return ELYSIUM_PLANE;
}

static int unitReformsToElysium(int unit) {
    return reformBanishElysium[0] && unitAbilityTotal(unit, ABILITY_HOMEPLANE, 0) <= 0 && unitWordPlane(unit, 0, 0) == ELYSIUM_PLANE;
}

typedef int (*ReturnsFn)(int unit);
static ReturnsFn nextReformBanishReturns;
static int reformBanishReturnsHook(int unit) {
    int answer = nextReformBanishReturns(unit);
    return answer ? answer : unitReformsToElysium(unit);
}

typedef void (*ReformFn)(int unit, int plane, int apply, int *x, int *y, int *monster, int *owner);
static ReformFn nextReformBanishReform;
static void reformBanishReformHook(int unit, int plane, int apply, int *x, int *y, int *monster, int *owner) {
    nextReformBanishReform(unit, plane, apply, x, y, monster, owner);
    if (*x >= 0 || !unitReformsToElysium(unit)) return;
    if (plane == 0 || plane == 2 || plane == 3) return;
    int rx = -1, ry = -1;
    if (unitAbilityTotal(unit, ABILITY_REFORMLOC, 0))
        GAME_FN(void (*)(int, int, int, int *, int *), RVA_UNIT_REFORMLOC)(REFORM_OWNER_INDEPENDENTS, unit, ELYSIUM_PLANE, &rx, &ry);
    else if (!GAME_FN(int (*)(int, int, int *, int *), RVA_RANDOM_SQUARE_OF_TERRAIN)(ELYSIUM_PLANE, TERRAIN_NORMAL_LOCATION, &rx, &ry))
        rx = ry = -1;
    if (apply) writeLog("reformplane_elysium", "unit=%d died_on=%d x=%d y=%d", unit, plane, rx, ry);
    if (rx < 0) return;
    *x = rx, *y = ry, *monster = -1, *owner = -1;
}

static int reformBanishUpkeepUnit(int unit, int player) {
    size_t at = (size_t)unit * UNIT_SIZE;
    return (short)G16(RVA_UNIT_PLAYER + at) == player && (short)G16(RVA_UNIT_HP + at) > 0 && (int)G32(RVA_UNIT_X + at) >= 0;
}

static void reformBanishUpkeepAfter(const CallInfo *call) {
    int player = (int)call->args[0];
    if (!reformBanishElysium[0]) return;
    int last = G32(RVA_UNIT_COUNT);
    for (int unit = 0; unit <= last && unit < UNIT_TABLE_MAX; unit++) {
        if (!reformBanishUpkeepUnit(unit, player) || reformBanishUnitPlane(unit) != ELYSIUM_PLANE || !unitReformsToElysium(unit)) continue;
        if (GAME_FN(unsigned long long (*)(int), RVA_UNIT_RESISTANCES)(unit) & CURE_HALF_RESISTANCES) continue;
        if (GAME_FN(int (*)(int), RVA_RANDOM)(100) < 25) GAME_FN(int (*)(int), RVA_UNIT_CURE_AFFLICTION)(unit);
    }
}

#define PLANAR_IMMORTALITY_ICON 0xab
static unsigned reformPlaneCardLine(int unit) {
    if (!unitReformsToElysium(unit)) return 0;
    return GAME_FN(AbilityLineFn, RVA_ABILITY_LIST)(PLANAR_IMMORTALITY_ICON, "Other Planar Immortality (%s)", (const char *)planeRecord(ELYSIUM_PLANE)) ? 1 : 0;
}

static void installReformBanishHooks(int banish, int elysium) {
    static int banishDone, destinationDone, reformDone;
    if (banish && !banishDone) {
        banishDone = 1;
        int ok = installComputedHook(SITE_UNIT_BANISHABLE) &&
                 wrapSite(SITE_UNIT_BANISHABLE, (void *)reformBanishBanishableHook, (void **)&nextReformBanishBanishable);
        writeInstallLogFields("reform_banish_hooks_installed", ok, 1, "hook=banishable");
    }
    if (banish && elysium && !destinationDone) {
        destinationDone = 1;
        installBattleBanish();
        int ok = banishAftermathIn && wrapSite(SITE_BANISH_DESTINATION, (void *)reformBanishDestinationHook, (void **)&nextReformBanishDestination);
        writeInstallLogFields("reform_banish_hooks_installed", ok, 1, "hook=banish_destination");
    }
    if (!banish && elysium && !reformDone) {
        reformDone = 1;
        int ok = installComputedHook(SITE_IMMORTAL_REFORM) +
                 wrapSite(SITE_IMMORTAL_REFORM, (void *)reformBanishReformHook, (void **)&nextReformBanishReform) +
                 wrapSite(SITE_UNIT_RETURNS, (void *)reformBanishReturnsHook, (void **)&nextReformBanishReturns) +
                 apiObserve(SITE_TURN_UNIT_UPKEEP, NULL, reformBanishUpkeepAfter);
        writeInstallLogFields("reform_banish_hooks_installed", ok, 4, "hook=reform_elysium");
    }
}

// ---- The words -----------------------------------------------------------------------------------
static const char *readReformBanishPlane(const char *args, int *vanilla, char *name, size_t size) {
    while (*args == ' ' || *args == '\t') args++;
    name[0] = 0;
    if (!*args || *args == '\r' || *args == '\n' || *args == '#') {
        *vanilla = REFORM_BANISH_NO_PLANE;
        return NULL;
    }
    if (*args == '"') {
        const char *rest = args;
        int len = readSpellQuoted(&rest, name, size);
        if (len <= 0) return "no_name";
        if (len >= PLANE_NAME_SIZE) return "bad_name";
        *vanilla = vanillaPlaneNamed(name);
        return NULL;
    }
    char *end;
    long n = strtol(args, &end, 10);
    if (end == args) return "bad_value";
    if (n < 0 || n >= PLANE_ELYSIUM2) return "bad_plane";
    *vanilla = (int)n;
    snprintf(name, size, "%s", VANILLA_PLANE_SHORT_NAMES[n]);
    return NULL;
}

static int addReformBanishRef(const char *word, int banish, int item, int record, int vanilla, const char *name, int mod) {
    int count, *pairs = reformBanishPairs(item, record, &count);
    if (!pairs || !growList((void **)&reformBanishRefs, &reformBanishRefCapacity, reformBanishRefCount + 1, sizeof reformBanishRefs[0])) {
        refuseC5mLine(word, spellModName(mod), "out_of_memory", "line=%d", G32(RVA_MOD_LINE));
        return 1;
    }
    ReformBanishRef *r = &reformBanishRefs[reformBanishRefCount];
    memset(r, 0, sizeof *r);
    r->item = item, r->record = record, r->banish = banish, r->slot = -1, r->vanilla = vanilla, r->plane = -1;
    r->line = G32(RVA_MOD_LINE);
    snprintf(r->name, sizeof r->name, "%.*s", PLANE_NAME_SIZE - 1, name);
    snprintf(r->mod, sizeof r->mod, "%s", spellModName(mod));
    int keep = reformBanishPairValue(pairs, count, ABILITY_HOMEPLANE_KEEP_OWNER) > 0;
    if (!setAbilityPair(pairs, count, reformBanishAbility(r), REFORM_BANISH_PLACEHOLDER + reformBanishRefCount, !item))
        return 0;
    if (!banish && !keep) {
        if (!setAbilityPair(pairs, count, ABILITY_HOMEPLANE_KEEP_OWNER, 1, !item)) {
            setAbilityPair(pairs, count, ABILITY_HOMEPLANE, 0, !item);
            return 0;
        }
        r->wroteKeep = 1;
    }
    reformBanishRefCount++;
    return 1;
}

static void reformBanishLine(const char *word, int banish, const char *args, int mod, int level) {
    if (level != 2) return;
    char name[PLANE_NAME_SIZE + 2];
    int vanilla = -1;
    const char *reason = readReformBanishPlane(args, &vanilla, name, sizeof name);
    if (reason) {
        refuseC5mLine(word, spellModName(mod), reason, "line=%d text=%.60s", G32(RVA_MOD_LINE), args);
        return;
    }
    if (vanilla == -1) notePlaneName(name, spellModName(mod));
    int monster = G32(RVA_MONSTER_CURRENT), item = G32(RVA_ITEM_CURRENT), records = 0;
    unsigned char *monsterAt = monsterRecord(monster);
    if (monsterAt) {
        records++;
        if (!addReformBanishRef(word, banish, 0, monster, vanilla, name, mod))
            refuseC5mLine(word, spellModName(mod), "too_many_abilities", "line=%d monster=%.48s max=%d", G32(RVA_MOD_LINE),
                          (const char *)monsterAt, MONSTER_ABILITY_PAIRS);
    }
    if (item >= 0 && item < tableRecords(TABLE_ITEM)) {
        records++;
        if (!addReformBanishRef(word, banish, 1, item, vanilla, name, mod))
            refuseC5mLine(word, spellModName(mod), "too_many_abilities", "line=%d item=%.48s max=%d", G32(RVA_MOD_LINE),
                          (const char *)(tableAddress(TABLE_ITEM) + (size_t)item * ITEM_SIZE), ITEM_ABILITY_PAIRS);
    }
    if (!records) refuseC5mLine(word, spellModName(mod), "no_monster_or_item", "line=%d", G32(RVA_MOD_LINE));
    installReformBanishHooks(banish, vanilla == ELYSIUM_PLANE || vanilla == REFORM_BANISH_NO_PLANE);
}

static void reformPlaneLine(const char *args, int mod, int level) { reformBanishLine("reformplane", 0, args, mod, level); }
static void banishPlaneLine(const char *args, int mod, int level) { reformBanishLine("banishplane", 1, args, mod, level); }

// ---- The passes and the planes' indices ---------------------------------------------------------
static void reformBanishBeforePass(int level) {
    if (level == 2) reformBanishRefCount = 0;
}

static int copyReformBanishRefs(int item, int source, int target) {
    int count = reformBanishRefCount, ok = 1, pairCount;
    int *pairs = reformBanishPairs(item, target, &pairCount);
    for (int i = 0; i < count && pairs; i++) {
        if (reformBanishRefs[i].item != item || reformBanishRefs[i].record != source) continue;
        for (int s = 0; s < pairCount && pairs[2 * s]; s++) {
            if (pairs[2 * s] != reformBanishAbility(&reformBanishRefs[i]) || pairs[2 * s + 1] != REFORM_BANISH_PLACEHOLDER + i) continue;
            if (!growList((void **)&reformBanishRefs, &reformBanishRefCapacity, reformBanishRefCount + 1, sizeof reformBanishRefs[0])) {
                pairs[2 * s + 1] = 0;
                ok = 0;
                break;
            }
            ReformBanishRef copy = reformBanishRefs[i];
            copy.record = target, copy.slot = -1, copy.wroteKeep = 0;
            reformBanishRefs[reformBanishRefCount] = copy;
            pairs[2 * s + 1] = REFORM_BANISH_PLACEHOLDER + reformBanishRefCount++;
            break;
        }
    }
    return ok;
}
static int copyMonsterReformBanishRefs(int source, int target) { return copyReformBanishRefs(0, source, target); }
static int copyItemReformBanishRefs(int source, int target) { return copyReformBanishRefs(1, source, target); }

static void findReformBanishSlots(void) {
    for (int i = 0; i < reformBanishRefCount; i++) {
        ReformBanishRef *r = &reformBanishRefs[i];
        if (r->slot != -1) continue;
        r->slot = -2;
        int count, *pairs = reformBanishPairs(r->item, r->record, &count);
        for (int s = 0; pairs && s < count && pairs[2 * s]; s++)
            if (pairs[2 * s] == reformBanishAbility(r) && pairs[2 * s + 1] == REFORM_BANISH_PLACEHOLDER + i) r->slot = s;
    }
    for (int i = 0; i < reformBanishRefCount; i++) {
        const ReformBanishRef *r = &reformBanishRefs[i];
        if (r->slot != -2 || !r->wroteKeep || reformBanishPlaneOf(r->item, r->record, 0) != -3) continue;
        int count, *pairs = reformBanishPairs(r->item, r->record, &count);
        for (int s = 0; pairs && s < count && pairs[2 * s]; s++)
            if (pairs[2 * s] == ABILITY_HOMEPLANE_KEEP_OWNER) pairs[2 * s + 1] = 0;
    }
}

static const ReformBanishRef *reformBanishRefOf(int item, int record, int banish) {
    for (int i = 0; i < reformBanishRefCount; i++) {
        const ReformBanishRef *r = &reformBanishRefs[i];
        if (r->slot >= 0 && r->item == item && r->record == record && r->banish == banish) return r;
    }
    return NULL;
}

static int reformBanishPlaneOf(int item, int record, int banish) {
    const ReformBanishRef *r = reformBanishRefOf(item, record, banish);
    return r ? r->plane : -3;
}

static int reformBanishNamedPlane(const ReformBanishRef *r, int *known) {
    *known = 1;
    if (r->vanilla >= 0) return r->vanilla;
    int index = planeIndexNamed(r->name);
    if (index < 0) *known = findCustomPlane(r->name) != NULL;
    return index;
}

static void resolveReformBanishPlanes(int planesKnown) {
    int resolved = 0, missing = 0;
    reformBanishLive[0] = reformBanishLive[1] = reformBanishElysium[0] = reformBanishElysium[1] = 0;
    for (int i = 0; i < reformBanishRefCount; i++) {
        ReformBanishRef *r = &reformBanishRefs[i];
        if (r->slot < 0) continue;
        int known = 1, plane = ELYSIUM_PLANE;
        if (r->vanilla != REFORM_BANISH_NO_PLANE) plane = reformBanishNamedPlane(r, &known);
        else {
            const ReformBanishRef *other = reformBanishRefOf(r->item, r->record, !r->banish);
            if (other && other->vanilla != REFORM_BANISH_NO_PLANE) plane = reformBanishNamedPlane(other, &known);
        }
        if (plane < 0) {
            missing++;
            if (planesKnown && !known)
                refuseC5mLine(r->banish ? "banishplane" : "reformplane", r->mod, "unknown_plane", "line=%d plane=%s", r->line, r->name);
        } else resolved++;
        r->plane = plane;
        reformBanishLive[r->banish]++;
        if (plane == ELYSIUM_PLANE) reformBanishElysium[r->banish]++;
        int count, *pairs = reformBanishPairs(r->item, r->record, &count);
        if (pairs && r->slot < count && pairs[2 * r->slot] == reformBanishAbility(r)) pairs[2 * r->slot + 1] = plane > 0 ? plane : 0;
    }
    if (reformBanishRefCount)
        writeLog("reform_banish_planes_resolved", "lines=%d resolved=%d not_in_world=%d planes_known=%d", reformBanishRefCount, resolved, missing, planesKnown);
}

static int unitWordPlane(int unit, int banish, int total) {
    int monster = unitMonsterNumber(unit);
    if (monster < 0) return -1;
    int want = total > 0 ? total : ELYSIUM_PLANE;
    if (reformBanishPlaneOf(0, monster, banish) == want) return want;
    int positions = unitExtraItemCount(unit) ? ITEM_POSITION_MAX : UNIT_ITEM_SLOTS;
    for (int i = 0; i < positions; i++) {
        int item = unitItemAt(unit, i);
        if (item >= 0 && reformBanishPlaneOf(1, item, banish) == want) return want;
    }
    return -1;
}

static void reformBanishWordsInit(void) {
    int words = apiAddModCommand("reformplane", reformPlaneLine) + apiAddModCommand("banishplane", banishPlaneLine);
    writeResultLog(words == 2, "reform_banish_words_installed", "words=%d of 2", words);
}
