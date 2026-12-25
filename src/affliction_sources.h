#pragma once

#define NEW_UNIT_CARD         (-2)
#define AFFLICTION_GAME_FIRST CUSTOM_AFFLICTIONS_MAX

// ---- An affliction by name ------------------------------------------------------------------------
static int readAfflictionChance(const char *word, const char *args, int mod, int alone, int *chance) {
    const char *p = args, *m = spellModName(mod);
    char name[CUSTOM_AFFLICTION_NAME_SIZE];
    int length = readSpellQuoted(&p, name, sizeof name);
    if (length <= 0 || length >= CUSTOM_AFFLICTION_NAME_SIZE) {
        refuseC5mLine(word, m, "no_name", "line=%d text=%.60s", G32(RVA_MOD_LINE), args);
        return -1;
    }
    int affliction = findCustomAffliction(name);
    if (!customAfflictionDeclared(affliction)) {
        int bit = gameAfflictionBitOfName(name);
        if (bit < 0) {
            refuseC5mLine(word, m, "unknown_affliction", "line=%d name=%.63s", G32(RVA_MOD_LINE), name);
            return -1;
        }
        affliction = AFFLICTION_GAME_FIRST + bit;
    }
    long long n = alone;
    skipSpaces(&p);
    if ((!isLineEnd(p) && !readSpellNumber(&p, &n)) || !isLineEnd(p) || n < 0 || n > 100) {
        refuseC5mLine(word, m, "bad_value", "line=%d text=%.60s min=0 max=100", G32(RVA_MOD_LINE), args);
        return -1;
    }
    *chance = (int)n;
    return affliction;
}

static void gameGiveGameAffliction(int unit, unsigned long long bits) { GAME_FN(void (*)(int, unsigned long long), RVA_ADD_AFFLICTION)(unit, bits); }
static void (*giveGameAffliction)(int unit, unsigned long long bits) = gameGiveGameAffliction;

static int rollAffliction(int unit, int affliction, int chance, int giver) {
    int custom = affliction < AFFLICTION_GAME_FIRST;
    if (custom && (!customAfflictionDeclared(affliction) || !ensureAfflictionStore() || unitAfflictionEntry(unit, affliction))) return 0;
    if (chance < 100 && afflictionRandom(100) >= chance) return 0;
    if (custom) return giveCustomAfflictionFrom(unit, affliction, giver);
    unsigned long long bits = 1ULL << (affliction - AFFLICTION_GAME_FIRST), had = AFFLICTION_WORD(unit);
    giveGameAffliction(unit, bits);
    return (AFFLICTION_WORD(unit) & bits & ~had) != 0;
}

// ---- startaff -------------------------------------------------------------------------------------
typedef struct { int monster, affliction, chance; } StartAffliction;
static StartAffliction *startAfflictions;
static int startAfflictionCount, startAfflictionCapacity;

static void startaffLine(const char *args, int mod, int level) {
    if (level != 2) return;
    int monster = G32(RVA_MONSTER_CURRENT), chance = 0;
    if (!monsterRecord(monster)) {
        refuseC5mLine("startaff", spellModName(mod), "no_monster", "line=%d text=%.60s", G32(RVA_MOD_LINE), args);
        return;
    }
    int affliction = readAfflictionChance("startaff", args, mod, 100, &chance);
    if (affliction < 0) return;
    if (!installCustomAfflictions()) {
        refuseC5mLine("startaff", spellModName(mod), "site_unavailable", "line=%d", G32(RVA_MOD_LINE));
        return;
    }
    for (int i = 0; i < startAfflictionCount; i++)
        if (startAfflictions[i].monster == monster && startAfflictions[i].affliction == affliction) {
            startAfflictions[i].chance = chance;
            return;
        }
    if (!growList((void **)&startAfflictions, &startAfflictionCapacity, startAfflictionCount + 1, sizeof *startAfflictions)) {
        refuseC5mLine("startaff", spellModName(mod), "out_of_memory", "line=%d", G32(RVA_MOD_LINE));
        return;
    }
    startAfflictions[startAfflictionCount++] = (StartAffliction){monster, affliction, chance};
}

static void clearStartAfflictions(int monster) {
    int kept = 0;
    for (int i = 0; i < startAfflictionCount; i++)
        if (startAfflictions[i].monster != monster) startAfflictions[kept++] = startAfflictions[i];
    startAfflictionCount = kept;
}

static int copyStartAfflictions(int source, int target) {
    clearStartAfflictions(target);
    int count = startAfflictionCount;
    for (int i = 0; i < count; i++) {
        if (startAfflictions[i].monster != source) continue;
        if (!growList((void **)&startAfflictions, &startAfflictionCapacity, startAfflictionCount + 1, sizeof *startAfflictions)) return 0;
        startAfflictions[startAfflictionCount] = startAfflictions[i];
        startAfflictions[startAfflictionCount++].monster = target;
    }
    return 1;
}

typedef struct { int unit, player; } CastBirth;
static CastBirth *castBirths;
static int castBirthCount, castBirthCapacity;

static void giveStartAfflictions(int unit, int commander) {
    if (!startAfflictionCount || commander == NEW_UNIT_CARD || !afflictionUnitInUse(unit)) return;
    size_t at = (size_t)unit * UNIT_SIZE;
    int monster = (short)G16(RVA_UNIT_MONSTER + at), player = (short)G16(RVA_UNIT_PLAYER + at), given = 0;
    if (player < 0) return;
    for (int i = 0; i < startAfflictionCount; i++)
        if (startAfflictions[i].monster == monster) given += rollAffliction(unit, startAfflictions[i].affliction, startAfflictions[i].chance, player);
    if (!given || !afflictionCastDepth) return;
    if (!growList((void **)&castBirths, &castBirthCapacity, castBirthCount + 1, sizeof *castBirths)) return;
    castBirths[castBirthCount++] = (CastBirth){unit, player};
}

static void settleCastBirths(void) {
    for (int i = 0; i < castBirthCount; i++) {
        int unit = castBirths[i].unit, was = castBirths[i].player;
        if (!afflictionUnitInUse(unit)) continue;
        size_t at = (size_t)unit * UNIT_SIZE;
        int monster = (short)G16(RVA_UNIT_MONSTER + at), player = (short)G16(RVA_UNIT_PLAYER + at);
        if (player == was) continue;
        for (int s = 0; s < startAfflictionCount; s++) {
            int k = startAfflictions[s].affliction;
            AfflictionEntry *e = startAfflictions[s].monster == monster && k < AFFLICTION_GAME_FIRST ? unitAfflictionEntry(unit, k) : NULL;
            if (!e || !e->value || e->value != afflictionGiverValue(k, was)) continue;
            e->value = afflictionGiverValue(k, player);
            noteAfflictionUnit(unit);
        }
    }
    castBirthCount = 0;
}

// ---- enchaff and enchenemyaff ------------------------------------------------------------------------
typedef struct {
    int ritual, others;
    int affliction, chance, line;
    char mod[64];
} EnchantAffliction;
static EnchantAffliction *enchantAfflictions;
static int enchantAfflictionCount, enchantAfflictionCapacity;
static const char *const ENCHANT_AFFLICTION_WORDS[2] = {"enchaff", "enchenemyaff"};

static void dropEnchantAffliction(int ritual, int others) {
    int kept = 0;
    for (int i = 0; i < enchantAfflictionCount; i++)
        if (enchantAfflictions[i].ritual != ritual || (others >= 0 && enchantAfflictions[i].others != others)) enchantAfflictions[kept++] = enchantAfflictions[i];
    enchantAfflictionCount = kept;
}

static void enchantAfflictionLine(int others, const char *args, int mod) {
    const char *word = ENCHANT_AFFLICTION_WORDS[others], *p = args, *m = spellModName(mod);
    long long off = -1;
    int chance = 0, affliction = -1, ritual = enchantLineRitual(word, m);
    if (ritual < 0) return;
    if (!(readSpellNumber(&p, &off) && isLineEnd(p) && !off)) {
        affliction = readAfflictionChance(word, args, mod, -1, &chance);
        if (affliction < 0) return;
    }
    dropEnchantAffliction(ritual, others);
    if (!chance) return;
    if (!growList((void **)&enchantAfflictions, &enchantAfflictionCapacity, enchantAfflictionCount + 1, sizeof *enchantAfflictions)) {
        refuseC5mLine(word, m, "out_of_memory", "line=%d", G32(RVA_MOD_LINE));
        return;
    }
    EnchantAffliction *e = &enchantAfflictions[enchantAfflictionCount++];
    *e = (EnchantAffliction){.ritual = ritual, .others = others, .affliction = affliction, .chance = chance, .line = G32(RVA_MOD_LINE)};
    snprintf(e->mod, sizeof e->mod, "%s", m);
}

static void enchaffLine(const char *args, int mod, int level) { if (level == 2) enchantAfflictionLine(0, args, mod); }
static void enchenemyaffLine(const char *args, int mod, int level) { if (level == 2) enchantAfflictionLine(1, args, mod); }

static int copyEnchantAfflictions(int source, int target) {
    if (source == target) return 1;
    dropEnchantAffliction(target, -1);
    int count = enchantAfflictionCount;
    for (int i = 0; i < count; i++) {
        if (enchantAfflictions[i].ritual != source) continue;
        if (!growList((void **)&enchantAfflictions, &enchantAfflictionCapacity, enchantAfflictionCount + 1, sizeof *enchantAfflictions)) return 0;
        enchantAfflictions[enchantAfflictionCount] = enchantAfflictions[i];
        enchantAfflictions[enchantAfflictionCount++].ritual = target;
    }
    return 1;
}

typedef struct { int x, y, owner; const EnchantAffliction *line; } LiveEnchantAffliction;
static LiveEnchantAffliction *liveEnchantAfflictions;
static int liveEnchantAfflictionCapacity;

static int listLiveEnchantAfflictions(void) {
    int n = 0;
    for (int i = 0, last = G32(RVA_LAST_ENCHANT); i <= last && i < ENCHANTS_MAX; i++) {
        const unsigned char *e = gameBase + RVA_ENCHANTS + (size_t)i * ENCHANT_SIZE;
        int x = *(const int *)(e + ENCHANT_X), y = *(const int *)(e + ENCHANT_Y);
        if (*(const int *)(e + ENCHANT_KIND) <= 0 || x < 0 || y < 0) continue;
        for (int r = 0; r < enchantAfflictionCount; r++) {
            if (enchantAfflictions[r].ritual != *(const int *)(e + ENCHANT_RITUAL)) continue;
            if (!growList((void **)&liveEnchantAfflictions, &liveEnchantAfflictionCapacity, n + 1, sizeof *liveEnchantAfflictions)) {
                writeLogError("enchant_afflictions_failed", "reason=out_of_memory lines=%d", n);
                return n;
            }
            liveEnchantAfflictions[n++] = (LiveEnchantAffliction){x, y, *(const int *)(e + ENCHANT_OWNER), &enchantAfflictions[r]};
        }
    }
    return n;
}

static void runEnchantAfflictions(const CallInfo *call) {
    (void)call;
    int lines = enchantAfflictionCount ? listLiveEnchantAfflictions() : 0, rolls = 0, given = 0;
    if (!lines) return;
    for (int u = 0, last = G32(RVA_UNIT_COUNT); u <= last && u < UNIT_TABLE_MAX; u++) {
        size_t at = (size_t)u * UNIT_SIZE;
        int x = G32(RVA_UNIT_X + at), y = G32(RVA_UNIT_X + 4 + at), player = (short)G16(RVA_UNIT_PLAYER + at);
        if (x < 0 || (short)G16(RVA_UNIT_HP + at) < 1 || !afflictionUnitInUse(u)) continue;
        for (int i = 0; i < lines; i++) {
            const LiveEnchantAffliction *l = &liveEnchantAfflictions[i];
            if (l->x != x || l->y != y || playerSameTeam(l->owner, player) == l->line->others) continue;
            rolls++;
            given += rollAffliction(u, l->line->affliction, l->line->chance, l->owner);
        }
    }
    writeLog("enchant_afflictions", "turn=%d enchantments=%d rolls=%d given=%d", G32(RVA_TURN), lines, rolls, given);
}

// ---- Around the pass -------------------------------------------------------------------------------
static void afflictionSourcesBeforePass(int level) {
    if (level == 2) startAfflictionCount = enchantAfflictionCount = castBirthCount = 0;
}

static void afflictionSourcesAfterPass(int level) {
    if (level != 2) return;
    for (int i = 0; i < enchantAfflictionCount; i++) {
        const EnchantAffliction *e = &enchantAfflictions[i];
        unsigned char *ritual = ritualWordRecord(e->ritual);
        int makes = 0, kept = 0;
        for (int s = 0; s < RITUAL_FX_MAX && ritualWordEffect(ritual, s)[0]; s++) {
            makes |= isEnchantMaker(ritualWordEffect(ritual, s)[0]);
            kept |= ritualWordEffect(ritual, s)[0] == RITUAL_FX_ENCH_KEPT;
        }
        const char *reason = !makes ? "no_squareench" : e->others && !kept ? "no_guildsquareench" : NULL;
        if (reason) writeLogWarning("enchant_effect_idle", "word=%s mod=%s line=%d ritual=%.48s reason=%s", ENCHANT_AFFLICTION_WORDS[e->others], e->mod, e->line, (const char *)ritual, reason);
    }
}

static void afflictionSourcesInit(void) {
    int words = apiAddModCommand("startaff", startaffLine) + apiAddModCommand("enchaff", enchaffLine) + apiAddModCommand("enchenemyaff", enchenemyaffLine);
    int month = apiObserve(SITE_AFTER_GAME_TURN, runEnchantAfflictions, NULL);
    writeResultLog(words == 3 && month, "affliction_sources_ready", "words=%d of 3 month=%d", words, month);
}
