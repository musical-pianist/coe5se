#pragma once

#define ENCHANT_NAME_SIZE   64
#define ENCHANT_NAMED_BIT   0x40000000
#define ENCHANT_AMOUNT_MAX  1000
#define ENCHANT_LIBRARY_MAX 10
#define ENCHANT_WORDS       26

typedef struct {
    char name[ENCHANT_NAME_SIZE];
    int kind, made, neededLine;
    char neededMod[64];
} EnchantName;
static EnchantName *enchantNames;
static int enchantNameCount, enchantNameCapacity;

typedef struct {
    int record, id, line;
    const char *word;
    char mod[64];
} EnchantEffectLine;
static EnchantEffectLine *enchantEffectLines;
static int enchantEffectLineCount, enchantEffectLineCapacity;

// ---- Names ----------------------------------------------------------------------------------------
static int enchantKindOfName(const char *name) { return (int)((afflictionNameHash(name) & (ENCHANT_NAMED_BIT - 1)) | ENCHANT_NAMED_BIT); }

static int isNamedEnchantKind(int kind) { return kind >= ENCHANT_NAMED_BIT; }

static EnchantName *enchantNameEntry(const char *word, const char *name, const char *mod) {
    int kind = enchantKindOfName(name);
    for (int i = 0; i < enchantNameCount; i++) {
        if (enchantNames[i].kind != kind) continue;
        if (!strcasecmp(enchantNames[i].name, name)) return &enchantNames[i];
        refuseC5mLine(word, mod, "name_clash", "line=%d name=%s number=%d taken_by=%s", G32(RVA_MOD_LINE), name, kind, enchantNames[i].name);
        return NULL;
    }
    if (!growList((void **)&enchantNames, &enchantNameCapacity, enchantNameCount + 1, sizeof enchantNames[0])) {
        refuseC5mLine(word, mod, "out_of_memory", "line=%d", G32(RVA_MOD_LINE));
        return NULL;
    }
    EnchantName *e = &enchantNames[enchantNameCount++];
    memset(e, 0, sizeof *e);
    snprintf(e->name, sizeof e->name, "%s", name);
    e->kind = kind;
    writeLog("enchant_named", "name=%s number=%d mod=%s", name, kind, mod);
    return e;
}

static int enchantLineRitual(const char *word, const char *mod) {
    int record = G32(RVA_RITUAL_CURRENT);
    if (record < 0 || record >= ritualSlotCount()) {
        refuseC5mLine(word, mod, "no_ritual", "line=%d", G32(RVA_MOD_LINE));
        return -1;
    }
    return record;
}

static void addEnchantEffect(const char *word, const char *mod, int record, int id, long long value) {
    if (!addRitualWordEffect(record, id, value))
        refuseC5mLine(word, mod, "too_many_effects", "line=%d ritual=%.48s max=%d", G32(RVA_MOD_LINE), (const char *)ritualWordRecord(record), RITUAL_FX_MAX);
}

static int isEnchantMaker(long long id) { return id == RITUAL_FX_SQUAREENCH || id == RITUAL_FX_ENCH_KEPT || id == RITUAL_FX_ENCH_STACK; }

static int ritualHasEnchant(int record, int id, int kind) {
    for (int s = 0; s < RITUAL_FX_MAX; s++) {
        const long long *fx = ritualWordEffect(ritualWordRecord(record), s);
        if (!fx[0]) break;
        if (fx[0] == id && (int)fx[1] == kind) return 1;
    }
    return 0;
}

static int dropEnchantLines(int record, int id, int kind) {
    long long kept[RITUAL_FX_MAX][2];
    int n = 0, dropped = 0;
    for (int s = 0; s < RITUAL_FX_MAX; s++) {
        const long long *fx = ritualWordEffect(ritualWordRecord(record), s);
        if (!fx[0]) break;
        if ((id ? fx[0] == id : isEnchantMaker(fx[0])) && (kind ? (int)fx[1] == kind : isNamedEnchantKind((int)fx[1]))) {
            dropped++;
            continue;
        }
        kept[n][0] = fx[0], kept[n++][1] = fx[1];
    }
    if (!dropped) return 0;
    for (int s = 0; s < n + dropped; s++) {
        long long *fx = ritualWordEffect(ritualWordRecord(record), s);
        fx[0] = s < n ? kept[s][0] : 0, fx[1] = s < n ? kept[s][1] : 0;
    }
    return dropped;
}

static void settleEnchantTerrain(int record) {
    long long moved[RITUAL_FX_MAX], *fx;
    int n = 0, at = 0, s = 0;
    for (; s < RITUAL_FX_MAX && (fx = ritualWordEffect(ritualWordRecord(record), s))[0] && !isEnchantMaker(fx[0]); s++)
        n += fx[0] == RITUAL_FX_ENCHREQTERR;
    if (!n || s == RITUAL_FX_MAX || !fx[0]) return;
    n = 0;
    for (int i = 0; i <= s; i++) {
        fx = ritualWordEffect(ritualWordRecord(record), i);
        long long id = fx[0], value = fx[1];
        if (id == RITUAL_FX_ENCHREQTERR) {
            moved[n++] = value;
            continue;
        }
        long long *to = ritualWordEffect(ritualWordRecord(record), at++);
        to[0] = id, to[1] = value;
    }
    for (int i = 0; i < n; i++) {
        fx = ritualWordEffect(ritualWordRecord(record), at++);
        fx[0] = RITUAL_FX_ENCHREQTERR, fx[1] = moved[i];
    }
}

static void setEnchantKind(const char *word, const char *mod, int record, int id, int kind) {
    if (ritualHasEnchant(record, id, kind)) return;
    if (id == RITUAL_FX_ENCHHEREREQ) dropRitualWordEffect(record, id);
    if (isEnchantMaker(id)) dropEnchantLines(record, 0, kind);
    addEnchantEffect(word, mod, record, id, kind);
    settleEnchantTerrain(record);
}

static void enchantKindLine(const char *word, int id, int makes, const char *args, int mod) {
    const char *p = args, *m = spellModName(mod);
    long long kind = 0;
    int record = enchantLineRitual(word, m);
    if (record < 0) return;
    skipSpaces(&p);
    if (*p != '"') {
        if (!readSpellNumber(&p, &kind) || !isLineEnd(p) || kind < 0 || kind >= ENCHANT_NAMED_BIT) {
            refuseC5mLine(word, m, "bad_value", "line=%d text=%.60s", G32(RVA_MOD_LINE), args);
            return;
        }
        if (kind) setEnchantKind(word, m, record, id, (int)kind);
        else dropRitualWordEffect(record, id);
        settleEnchantTerrain(record);
        return;
    }
    char name[ENCHANT_NAME_SIZE];
    if (readTagName(&p, name, sizeof name) <= 0) {
        refuseC5mLine(word, m, "no_name", "line=%d text=%.60s max=%d", G32(RVA_MOD_LINE), args, ENCHANT_NAME_SIZE - 1);
        return;
    }
    if (!isLineEnd(p)) {
        refuseC5mLine(word, m, "bad_value", "line=%d text=%.60s", G32(RVA_MOD_LINE), args);
        return;
    }
    EnchantName *e = enchantNameEntry(word, name, m);
    if (!e) return;
    if (makes) e->made = 1;
    else if (!e->neededLine) {
        e->neededLine = G32(RVA_MOD_LINE);
        snprintf(e->neededMod, sizeof e->neededMod, "%s", m);
    }
    setEnchantKind(word, m, record, id, e->kind);
}

static int isNamedEnchantLine(const char *line, size_t len, int level) {
    if (level != 2 || (!spellWordIs(line, len, "squareench") && !spellWordIs(line, len, "enchherereq"))) return 0;
    const char *args = line + len;
    skipSpaces(&args);
    return *args == '"';
}

static int enchantNumberLine(const char *line, size_t len) {
    const char *p = line + len;
    long long kind = -1;
    int record = G32(RVA_RITUAL_CURRENT), asks = spellWordIs(line, len, "enchherereq"), dropped;
    if (record < 0 || record >= ritualSlotCount() || !readSpellNumber(&p, &kind) || !isLineEnd(p)) return 0;
    if (kind < 0 || (kind && !asks)) return 0;
    dropped = dropEnchantLines(record, asks ? RITUAL_FX_ENCHHEREREQ : RITUAL_FX_SQUAREENCH, 0);
    if (dropped) settleEnchantTerrain(record);
    return dropped && !kind;
}

static int enchantNameLineHook(const char *line, size_t len, int mod, int level) {
    if (level != 2 || (!spellWordIs(line, len, "squareench") && !spellWordIs(line, len, "enchherereq"))) return 0;
    if (!isNamedEnchantLine(line, len, level)) return enchantNumberLine(line, len);
    const char *args = line + len;
    skipSpaces(&args);
    if (spellWordIs(line, len, "squareench")) enchantKindLine("squareench", RITUAL_FX_SQUAREENCH, 1, args, mod);
    else enchantKindLine("enchherereq", RITUAL_FX_ENCHHEREREQ, 0, args, mod);
    return 1;
}

// ---- The monthly effects ---------------------------------------------------------------------------
static void enchantValueLine(const char *word, int id, int min, int max, const char *args, int mod) {
    const char *p = args, *m = spellModName(mod);
    long long value = 0;
    int record = enchantLineRitual(word, m);
    if (record < 0) return;
    if (!readSpellNumber(&p, &value) || !isLineEnd(p) || value < min || value > max) {
        refuseC5mLine(word, m, "bad_value", "line=%d text=%.60s min=%d max=%d", G32(RVA_MOD_LINE), args, min, max);
        return;
    }
    dropRitualWordEffect(record, id);
    if (!value) return;
    addEnchantEffect(word, m, record, id, value);
    if (id < RITUAL_FX_ENCH_GOLD || id > RITUAL_FX_ENCH_SEA_PERCENT) return;
    if (!growList((void **)&enchantEffectLines, &enchantEffectLineCapacity, enchantEffectLineCount + 1, sizeof enchantEffectLines[0])) return;
    EnchantEffectLine *e = &enchantEffectLines[enchantEffectLineCount++];
    e->record = record, e->id = id, e->line = G32(RVA_MOD_LINE), e->word = word;
    snprintf(e->mod, sizeof e->mod, "%s", m);
}

static void enchantSwitchLine(const char *word, int id, const char *args, int mod) {
    skipSpaces(&args);
    enchantValueLine(word, id, 0, 1, isLineEnd(args) ? "1" : args, mod);
}

#define ENCHANT_KIND_WORD(fn, word, id, makes) \
    static void fn(const char *args, int mod, int level) { if (level == 2) enchantKindLine(word, id, makes, args, mod); }
#define ENCHANT_VALUE_WORD(fn, word, id, min, max) \
    static void fn(const char *args, int mod, int level) { if (level == 2) enchantValueLine(word, id, min, max, args, mod); }
#define ENCHANT_SWITCH_WORD(fn, word, id) \
    static void fn(const char *args, int mod, int level) { if (level == 2) enchantSwitchLine(word, id, args, mod); }

ENCHANT_KIND_WORD(guildsquareenchLine, "guildsquareench", RITUAL_FX_ENCH_KEPT, 1)
ENCHANT_KIND_WORD(remsquareenchLine, "remsquareench", RITUAL_FX_ENCH_REMOVE, 0)
ENCHANT_KIND_WORD(incsquareenchLine, "incsquareench", RITUAL_FX_ENCH_STACK, 1)
ENCHANT_KIND_WORD(noenchherereqLine, "noenchherereq", RITUAL_FX_NOENCHHEREREQ, 0)
ENCHANT_SWITCH_WORD(purgeguildsLine, "purgeguilds", RITUAL_FX_GUILD_PURGE)
ENCHANT_SWITCH_WORD(enchhideLine, "enchhide", RITUAL_FX_ENCH_HIDDEN)
ENCHANT_VALUE_WORD(enchgoldLine, "enchgold", RITUAL_FX_ENCH_GOLD, -ENCHANT_AMOUNT_MAX, ENCHANT_AMOUNT_MAX)
ENCHANT_VALUE_WORD(enchenemygoldLine, "enchenemygold", RITUAL_FX_ENCH_GOLD_OTHERS, -ENCHANT_AMOUNT_MAX, ENCHANT_AMOUNT_MAX)
ENCHANT_VALUE_WORD(enchironLine, "enchiron", RITUAL_FX_ENCH_IRON, -ENCHANT_AMOUNT_MAX, ENCHANT_AMOUNT_MAX)
ENCHANT_VALUE_WORD(enchenemyironLine, "enchenemyiron", RITUAL_FX_ENCH_IRON_OTHERS, -ENCHANT_AMOUNT_MAX, ENCHANT_AMOUNT_MAX)
ENCHANT_VALUE_WORD(enchtradeLine, "enchtrade", RITUAL_FX_ENCH_TRADE, -ENCHANT_AMOUNT_MAX, ENCHANT_AMOUNT_MAX)
ENCHANT_VALUE_WORD(enchenemytradeLine, "enchenemytrade", RITUAL_FX_ENCH_TRADE_OTHERS, -ENCHANT_AMOUNT_MAX, ENCHANT_AMOUNT_MAX)
ENCHANT_VALUE_WORD(enchlibraryLine, "enchlibrary", RITUAL_FX_ENCH_LIBRARY, 0, ENCHANT_LIBRARY_MAX)
ENCHANT_VALUE_WORD(enchsummonLine, "enchsummon", RITUAL_FX_ENCH_SUMMON, 0, 100)
ENCHANT_VALUE_WORD(enchenemysummonLine, "enchenemysummon", RITUAL_FX_ENCH_SUMMON_LOST, 0, 100)
ENCHANT_VALUE_WORD(enchitemLine, "enchitem", RITUAL_FX_ENCH_ITEM_OFFERS, 0, 100)
ENCHANT_VALUE_WORD(enchgoldbonusLine, "enchgoldbonus", RITUAL_FX_ENCH_GOLD_PERCENT, 0, 100)
ENCHANT_VALUE_WORD(enchironbonusLine, "enchironbonus", RITUAL_FX_ENCH_IRON_PERCENT, 0, 100)
ENCHANT_VALUE_WORD(enchtradebonusLine, "enchtradebonus", RITUAL_FX_ENCH_TRADE_PERCENT, 0, 100)
ENCHANT_VALUE_WORD(enchminebonusLine, "enchminebonus", RITUAL_FX_ENCH_MINE_PERCENT, -100, 100)
ENCHANT_VALUE_WORD(enchseabonusLine, "enchseabonus", RITUAL_FX_ENCH_SEA_PERCENT, -100, 100)
ENCHANT_VALUE_WORD(enchpirateLine, "enchpirate", RITUAL_FX_ENCH_PIRATES, 0, 2)
ENCHANT_SWITCH_WORD(enchadventurerLine, "enchadventurer", RITUAL_FX_ENCH_ADVENTURERS)
ENCHANT_VALUE_WORD(enchbrigandLine, "enchbrigand", RITUAL_FX_ENCH_BRIGANDS, 0, 4)
ENCHANT_VALUE_WORD(enchmercLine, "enchmerc", RITUAL_FX_ENCH_MERCENARIES, 0, 4)
ENCHANT_SWITCH_WORD(enchfortLine, "enchfort", RITUAL_FX_ENCH_FORT)

// ---- Around the pass -------------------------------------------------------------------------------
static void enchantWordsBeforePass(int level) {
    if (level == 2) enchantNameCount = enchantEffectLineCount = 0;
}

static int isEnchantForOthers(int id) {
    return id == RITUAL_FX_ENCH_GOLD_OTHERS || id == RITUAL_FX_ENCH_IRON_OTHERS || id == RITUAL_FX_ENCH_TRADE_OTHERS || id == RITUAL_FX_ENCH_SUMMON_LOST;
}

static void finishNamedEnchantRituals(void) {
    for (int r = 1, slots = ritualSlotCount(); r < slots; r++) {
        int makers = 0, named = 0, pays = 0;
        for (int s = 0; s < RITUAL_FX_MAX; s++) {
            const long long *fx = ritualWordEffect(ritualWordRecord(r), s);
            int kind = (int)fx[1];
            if (!fx[0]) break;
            pays |= fx[0] >= RITUAL_FX_ENCH_GOLD && fx[0] <= RITUAL_FX_ENCH_SEA_PERCENT;
            if (!isEnchantMaker(fx[0]) || kind <= 0) continue;
            makers++, named |= isNamedEnchantKind(kind);
            if (fx[0] != RITUAL_FX_ENCH_KEPT || !isNamedEnchantKind(kind)) continue;
            if (ritualHasEnchant(r, RITUAL_FX_NOENCHHEREREQ, kind) || ritualHasEnchant(r, RITUAL_FX_ENCH_REMOVE, kind)) continue;
            const char *reason = ritualHasEnchant(r, RITUAL_FX_ENCHHEREREQ, kind) ? "enchherereq" : addRitualWordEffect(r, RITUAL_FX_NOENCHHEREREQ, kind) ? NULL : "too_many_effects";
            if (reason) writeLogWarning("enchant_stacks", "ritual=%.48s number=%d reason=%s", (const char *)ritualWordRecord(r), kind, reason);
        }
        if (makers > 1 && named && pays) writeLogWarning("enchant_pays_twice", "ritual=%.48s enchantments=%d reason=two_makers", (const char *)ritualWordRecord(r), makers);
    }
}

static void enchantWordsAfterPass(int level) {
    if (level != 2) return;
    for (int i = 0; i < enchantNameCount; i++)
        if (!enchantNames[i].made && enchantNames[i].neededLine)
            writeLogWarning("enchant_never_made", "name=%s mod=%s line=%d reason=no_ritual_makes_it", enchantNames[i].name, enchantNames[i].neededMod, enchantNames[i].neededLine);
    for (int i = 0; i < enchantEffectLineCount; i++) {
        const EnchantEffectLine *e = &enchantEffectLines[i];
        unsigned char *ritual = ritualWordRecord(e->record);
        int makes = 0, stands = 0, kept = 0;
        for (int s = 0; s < RITUAL_FX_MAX && ritualWordEffect(ritual, s)[0]; s++) {
            makes |= isEnchantMaker(ritualWordEffect(ritual, s)[0]);
            stands |= ritualWordEffect(ritual, s)[0] == e->id;
            kept |= ritualWordEffect(ritual, s)[0] == RITUAL_FX_ENCH_KEPT;
        }
        if (!stands) continue;
        int summons = e->id == RITUAL_FX_ENCH_SUMMON || e->id == RITUAL_FX_ENCH_SUMMON_LOST;
        const char *reason = !makes ? "no_squareench" : summons && !ritual[RITUAL_STRINGS] ? "no_addstring" : isEnchantForOthers(e->id) && !kept ? "no_guildsquareench" : NULL;
        if (reason) writeLogWarning("enchant_effect_idle", "word=%s mod=%s line=%d ritual=%.48s reason=%s", e->word, e->mod, e->line, (const char *)ritual, reason);
    }
    if (enchantNameCount) finishNamedEnchantRituals();
}

// ---- enchreqterr of a LAN client's named enchantment -------------------------------------------------
static int ritualEnchantTerrain(int record, int kind) {
    int ours = 0, terrain = -1;
    for (int s = 0; s < RITUAL_FX_MAX; s++) {
        const long long *fx = ritualWordEffect(ritualWordRecord(record), s);
        if (!fx[0]) break;
        if (isEnchantMaker(fx[0])) ours = (int)fx[1] == kind;
        else if (ours && fx[0] == RITUAL_FX_ENCHREQTERR) terrain = (int)fx[1];
    }
    return terrain;
}

static void enchantTerrainsBeforeTurn(const CallInfo *call) {
    (void)call;
    if (!isNetworkGame()) return;
    for (int i = 0, last = G32(RVA_LAST_ENCHANT); i <= last && i < ENCHANTS_MAX; i++) {
        unsigned char *e = gameBase + RVA_ENCHANTS + (size_t)i * ENCHANT_SIZE;
        int kind = *(const int *)(e + ENCHANT_KIND), ritual = *(const int *)(e + ENCHANT_RITUAL), *terrain = (int *)(e + ENCHANT_TERRAIN);
        if (!isNamedEnchantKind(kind) || *terrain != -1 || ritual <= 0 || ritual >= ritualSlotCount()) continue;
        *terrain = ritualEnchantTerrain(ritual, kind);
        if (*terrain != -1) writeLog("enchant_terrain_restored", "index=%d ritual=%d terrain=%d", i, ritual, *terrain);
    }
}

static void enchantWordsInit(void) {
    int words = apiAddModCommand("guildsquareench", guildsquareenchLine) + apiAddModCommand("remsquareench", remsquareenchLine) +
                apiAddModCommand("incsquareench", incsquareenchLine) + apiAddModCommand("noenchherereq", noenchherereqLine) +
                apiAddModCommand("purgeguilds", purgeguildsLine) + apiAddModCommand("enchhide", enchhideLine) +
                apiAddModCommand("enchgold", enchgoldLine) + apiAddModCommand("enchenemygold", enchenemygoldLine) +
                apiAddModCommand("enchiron", enchironLine) + apiAddModCommand("enchenemyiron", enchenemyironLine) +
                apiAddModCommand("enchtrade", enchtradeLine) + apiAddModCommand("enchenemytrade", enchenemytradeLine) +
                apiAddModCommand("enchlibrary", enchlibraryLine) + apiAddModCommand("enchsummon", enchsummonLine) +
                apiAddModCommand("enchenemysummon", enchenemysummonLine) + apiAddModCommand("enchitem", enchitemLine) +
                apiAddModCommand("enchgoldbonus", enchgoldbonusLine) + apiAddModCommand("enchironbonus", enchironbonusLine) +
                apiAddModCommand("enchtradebonus", enchtradebonusLine) + apiAddModCommand("enchminebonus", enchminebonusLine) +
                apiAddModCommand("enchseabonus", enchseabonusLine) + apiAddModCommand("enchpirate", enchpirateLine) +
                apiAddModCommand("enchadventurer", enchadventurerLine) + apiAddModCommand("enchbrigand", enchbrigandLine) +
                apiAddModCommand("enchmerc", enchmercLine) + apiAddModCommand("enchfort", enchfortLine);
    int month = apiObserve(SITE_AFTER_GAME_TURN, enchantTerrainsBeforeTurn, NULL);
    writeResultLog(words == ENCHANT_WORDS && month, "enchant_words_installed", "words=%d of %d month=%d", words, ENCHANT_WORDS, month);
}
