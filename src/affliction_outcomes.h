#pragma once

// ---- The block's stat words ----------------------------------------------------------------------
#define AFFLICTION_STAT_WORDS_MAX 6
#define AFFLICTION_STAT_LIMIT     1000
static const struct { const char *word; int stat; CallSite site; } AFFLICTION_STAT_WORDS[AFFLICTION_STAT_WORDS_MAX] = {
    {"str", 0, SITE_UNIT_STRENGTH_BONUS}, {"morale", 1, SITE_UNIT_MORALE}, {"mr", 2, SITE_UNIT_MR},
    {"rank", 3, SITE_UNIT_BATTLE_RANK}, {"hp", 4, SITE_UNIT_MAX_HP}, {"armor", 9, SITE_UNIT_ARMOR},
};
static int afflictionWordStats[CUSTOM_AFFLICTIONS_MAX][AFFLICTION_STAT_WORDS_MAX];

static int gameUnitMindless(int unit) { return GAME_FN(int (*)(int), RVA_UNIT_MINDLESS)(unit); }
static int (*afflictionUnitMindless)(int) = gameUnitMindless;

static u64 addAfflictionWordStat(int unit, int k, int stat, u64 value) {
    for (int w = 0; w < AFFLICTION_STAT_WORDS_MAX; w++) {
        if (AFFLICTION_STAT_WORDS[w].stat != stat || !afflictionWordStats[k][w]) continue;
        if (AFFLICTION_STAT_WORDS[w].site == SITE_UNIT_MORALE && afflictionUnitMindless(unit)) return value;
        int was = (int)value, now = was + afflictionWordStats[k][w];
        if (AFFLICTION_STAT_WORDS[w].site == SITE_UNIT_MAX_HP && now < 1 && was >= 1) now = 1;
        if (AFFLICTION_STAT_WORDS[w].site == SITE_UNIT_BATTLE_RANK && was >= -1 && was <= 1) now = now < -1 ? -1 : now > 1 ? 1 : now;
        return (u64)(long long)now;
    }
    return value;
}

static void noteAfflictionWordStats(int k) {
    for (int w = 0; w < AFFLICTION_STAT_WORDS_MAX; w++) {
        unsigned bit = 1u << AFFLICTION_STAT_WORDS[w].stat;
        if (!afflictionWordStats[k][w] || (customAfflictions[k].effectStats & bit)) continue;
        customAfflictions[k].effectStats |= bit;
        afflictionStatHolders[AFFLICTION_STAT_WORDS[w].stat] += customAfflictions[k].holders;
    }
}

// ---- growtime and the actions under it -------------------------------------------------------------
enum { AFFLICTION_KILLUNIT, AFFLICTION_NEWUNITS, AFFLICTION_MESSAGE, AFFLICTION_ADDSTRING, AFFLICTION_ACTION_WORDS };
static const char *const AFFLICTION_ACTION_NAMES[AFFLICTION_ACTION_WORDS] = {"killunit", "newunits", "message", "addstring"};
#define AFFLICTION_ACTION_TEXT_SIZE 1024
#define AFFLICTION_STRINGS_MAX      64
#define AFFLICTION_REMOVES_UNIT     9999
#define AFFLICTION_NO_GIVER         (-1)
#define AFFLICTION_INDEPENDENTS     24

typedef struct {
    int kind, word;
    int mod;
    int number;
    char text[AFFLICTION_ACTION_TEXT_SIZE];
} AfflictionAction;
static AfflictionAction *afflictionActions;
static int afflictionActionCount, afflictionActionCapacity;
static int afflictionGrowtimes[CUSTOM_AFFLICTIONS_MAX];

// ---- The weapons and items that give one -----------------------------------------------------------
typedef struct { int record, kind, chance, mod; } AfflictionGiver;
static AfflictionGiver *afflictionWeapons, *afflictionItems;
static int afflictionWeaponCount, afflictionWeaponCapacity, afflictionItemCount, afflictionItemCapacity;

static int installAfflictionUpkeep(void);

static void afflictionOutcomesBeforePass(void) {
    memset(afflictionWordStats, 0, sizeof afflictionWordStats);
    memset(afflictionGrowtimes, 0, sizeof afflictionGrowtimes);
    afflictionActionCount = afflictionWeaponCount = afflictionItemCount = 0;
    recountAfflictionStats();
}

static void clearAfflictionOutcomes(int k) {
    memset(afflictionWordStats[k], 0, sizeof afflictionWordStats[k]);
    afflictionGrowtimes[k] = 0;
    int kept = 0;
    for (int i = 0; i < afflictionActionCount; i++)
        if (afflictionActions[i].kind != k) afflictionActions[kept++] = afflictionActions[i];
    afflictionActionCount = kept;
    recountAfflictionStats();
}

static int afflictionStatWord(const char *line, size_t len) {
    for (int w = 0; w < AFFLICTION_STAT_WORDS_MAX; w++)
        if (spellWordIs(line, len, AFFLICTION_STAT_WORDS[w].word)) return w;
    return -1;
}

static int afflictionActionWord(const char *line, size_t len) {
    for (int w = 0; w < AFFLICTION_ACTION_WORDS; w++)
        if (spellWordIs(line, len, AFFLICTION_ACTION_NAMES[w])) return w;
    return -1;
}

static int isAfflictionOutcomeWord(const char *line, size_t len) {
    return spellWordIs(line, len, "growtime") || afflictionStatWord(line, len) >= 0 || afflictionActionWord(line, len) >= 0;
}

static int afflictionTextCount(const char *text, int *bad) {
    int n = 0;
    *bad = 0;
    for (;;) {
        skipSpaces(&text);
        if (isLineEnd(text)) return n;
        const char *close = *text == '"' ? strchr(text + 1, '"') : NULL;
        if (!close || close == text + 1) return *bad = 1, n;
        n++, text = close + 1;
    }
}

static const char *readAfflictionAction(int word, const char *args, AfflictionAction *a) {
    const char *p = args;
    long long n = 0;
    if (word == AFFLICTION_ADDSTRING && (!afflictionBlock.strings || afflictionBlock.strings >= AFFLICTION_STRINGS_MAX))
        return afflictionBlock.strings ? "too_many_options" : "no_newunits";
    if (word != AFFLICTION_ADDSTRING && !readSpellNumber(&p, &n)) return "bad_value";
    int lowest = word == AFFLICTION_KILLUNIT ? 1 : -4;
    if (word != AFFLICTION_ADDSTRING && (n < lowest || n > (word == AFFLICTION_KILLUNIT ? INT_MAX : PLAYER_SLOTS_MOVED - 1) || (word == AFFLICTION_NEWUNITS && n == -1))) return "bad_value";
    a->number = (int)n;
    if (word == AFFLICTION_KILLUNIT) return isLineEnd(p) ? NULL : "bad_value";
    skipSpaces(&p);
    int bad, texts = afflictionTextCount(p, &bad);
    if (word == AFFLICTION_NEWUNITS && texts > 1) return "use_addstring";
    if (bad || texts != 1) return "no_text";
    if (word == AFFLICTION_MESSAGE && !textDraws(p + 1, strcspn(p + 1, "\""))) return "no_text";
    size_t length = strcspn(p + 1, "\"");
    if (length >= sizeof a->text) return "text_too_long";
    memcpy(a->text, p + 1, length), a->text[length] = '\0';
    return NULL;
}

static int afflictionOutcomeLine(const char *line, size_t len, const char *args, int k, int mod) {
    int stat = afflictionStatWord(line, len), action = afflictionActionWord(line, len), grow = spellWordIs(line, len, "growtime");
    if (stat < 0 && action < 0 && !grow) return 0;
    const char *word = stat >= 0 ? AFFLICTION_STAT_WORDS[stat].word : action >= 0 ? AFFLICTION_ACTION_NAMES[action] : "growtime", *reason = NULL;
    if (action >= 0) {
        AfflictionAction a = {.kind = k, .word = action, .mod = mod};
        reason = readAfflictionAction(action, args, &a);
        if (!reason && !growList((void **)&afflictionActions, &afflictionActionCapacity, afflictionActionCount + 1, sizeof *afflictionActions)) {
            reason = "out_of_memory";
        } else if (!reason) {
            afflictionActions[afflictionActionCount++] = a;
            if (action == AFFLICTION_NEWUNITS) afflictionBlock.strings = 1;
            if (action == AFFLICTION_ADDSTRING) afflictionBlock.strings++;
        }
    } else {
        const char *p = args;
        long long n = 0;
        int *have = grow ? &afflictionGrowtimes[k] : &afflictionWordStats[k][stat];
        if (!readSpellNumber(&p, &n) || !isLineEnd(p) || n < (grow ? 1 : -AFFLICTION_STAT_LIMIT) || n > (grow ? INT_MAX - 2 : AFFLICTION_STAT_LIMIT)) reason = "bad_value";
        else if (grow ? !installAfflictionUpkeep() : n && !installAfflictionStat(AFFLICTION_STAT_WORDS[stat].stat)) reason = "site_unavailable";
        else *have = (int)n;
        if (!reason && !grow) noteAfflictionWordStats(k);
    }
    if (reason)
        refuseC5mLine(word, spellModName(mod), reason, "line=%d name=%.63s text=%.60s", G32(RVA_MOD_LINE), customAfflictions[k].name, args);
    return 1;
}

// ---- Giving --------------------------------------------------------------------------------------
static int afflictionGiverValue(int k, int player) { return afflictionGrowtimes[k] && player >= 0 ? player + 1 : 0; }

static const AfflictionGiver *afflictionGiverOf(const AfflictionGiver *list, int count, int record) {
    for (int i = 0; i < count; i++)
        if (list[i].record == record) return &list[i];
    return NULL;
}

static int readAfflictionGiver(const char *word, const char *args, int mod, AfflictionGiver *g) {
    const char *p = args;
    long long chance = 100;
    g->kind = readAfflictionName(&p, word, spellModName(mod), args);
    if (g->kind < 0) return 0;
    skipSpaces(&p);
    if (!isLineEnd(p) && (!readSpellNumber(&p, &chance) || !isLineEnd(p) || chance < 0 || chance > 100)) {
        refuseC5mLine(word, spellModName(mod), "bad_value", "line=%d text=%.60s min=0 max=100", G32(RVA_MOD_LINE), args);
        return 0;
    }
    g->chance = (int)chance;
    return 1;
}

static const char *afflictionDmgLine(const char *line, const char *args, int named, int mod) {
    int weapon = G32(RVA_WEAPON_CURRENT);
    if (weapon < 0 || weapon >= tableRecords(TABLE_WEAPON)) {
        if (!named) return line;
        refuseC5mLine("dmg", spellModName(mod), "no_weapon", "line=%d text=%.60s", G32(RVA_MOD_LINE), args);
        return NULL;
    }
    AfflictionGiver g = {weapon, -1, 100, mod};
    if (named && !readAfflictionGiver("dmg", args, mod, &g)) return NULL;
    if (named && !weaponHitHooksIn) {
        refuseC5mLine("dmg", spellModName(mod), "site_unavailable", "line=%d text=%.60s", G32(RVA_MOD_LINE), args);
        return NULL;
    }
    if (named && !growList((void **)&afflictionWeapons, &afflictionWeaponCapacity, afflictionWeaponCount + 1, sizeof *afflictionWeapons)) {
        refuseC5mLine("dmg", spellModName(mod), "out_of_memory", "line=%d", G32(RVA_MOD_LINE));
        return NULL;
    }
    for (int i = 0; i < afflictionWeaponCount; i++)
        if (afflictionWeapons[i].record == weapon) afflictionWeapons[i--] = afflictionWeapons[--afflictionWeaponCount];
    if (!named) return line;
    afflictionWeapons[afflictionWeaponCount++] = g;
    return "dmgtype 12";
}

static void afflictionItemLine(const char *args, int mod) {
    AfflictionGiver g = {G32(RVA_ITEM_CURRENT), -1, 100, mod};
    if (!readAfflictionGiver("makeaff", args, mod, &g)) return;
    if (!installAfflictionUpkeep()) {
        refuseC5mLine("makeaff", spellModName(mod), "site_unavailable", "line=%d", G32(RVA_MOD_LINE));
        return;
    }
    for (int i = 0; i < afflictionItemCount; i++)
        if (afflictionItems[i].record == g.record && afflictionItems[i].kind == g.kind) {
            afflictionItems[i].chance = g.chance;
            return;
        }
    if (!growList((void **)&afflictionItems, &afflictionItemCapacity, afflictionItemCount + 1, sizeof *afflictionItems)) {
        refuseC5mLine("makeaff", spellModName(mod), "out_of_memory", "line=%d", G32(RVA_MOD_LINE));
        return;
    }
    afflictionItems[afflictionItemCount++] = g;
}

static void clearItemAfflictions(int item) {
    int kept = 0;
    for (int i = 0; i < afflictionItemCount; i++)
        if (afflictionItems[i].record != item) afflictionItems[kept++] = afflictionItems[i];
    afflictionItemCount = kept;
}

static void copyItemAfflictions(int source, int target) {
    clearItemAfflictions(target);
    int count = afflictionItemCount;
    for (int i = 0; i < count; i++)
        if (afflictionItems[i].record == source &&
            growList((void **)&afflictionItems, &afflictionItemCapacity, afflictionItemCount + 1, sizeof *afflictionItems)) {
            afflictionItems[afflictionItemCount] = afflictionItems[i];
            afflictionItems[afflictionItemCount++].record = target;
        }
}

static int afflictionHitTakes(int weapon, int target) {
    const AfflictionGiver *g = afflictionWeaponCount ? afflictionGiverOf(afflictionWeapons, afflictionWeaponCount, weapon) : NULL;
    if (!g || weaponDamageType(weapon) != 12 || !afflictionUnitInUse(target) || unitAfflictionEntry(target, g->kind)) return 1;
    if (g->chance < 100 && afflictionRandom(100) >= g->chance) return 0;
    return !customAfflictionResisted(target, g->kind);
}

static int weaponGivesAffliction(int weapon) {
    const AfflictionGiver *g = afflictionWeaponCount ? afflictionGiverOf(afflictionWeapons, afflictionWeaponCount, weapon) : NULL;
    return g && weaponDamageType(weapon) == 12 && customAfflictionDeclared(g->kind);
}

static int afflictionHitHeld(int weapon, int target) {
    const AfflictionGiver *g = afflictionWeaponCount ? afflictionGiverOf(afflictionWeapons, afflictionWeaponCount, weapon) : NULL;
    return g && weaponDamageType(weapon) == 12 && afflictionUnitInUse(target) && unitAfflictionEntry(target, g->kind) != NULL;
}

static int afflictionHitUseless(int weapon, int target) {
    const AfflictionGiver *g = afflictionWeaponCount ? afflictionGiverOf(afflictionWeapons, afflictionWeaponCount, weapon) : NULL;
    if (!g || weaponDamageType(weapon) != 12 || !afflictionUnitInUse(target) || unitAfflictionEntry(target, g->kind)) return 0;
    return afflictionResistance(target, g->kind) >= AFFRES_IMMUNE;
}

static void giveAfflictionHit(int attacker, int target, int weapon) {
    const AfflictionGiver *g = afflictionWeaponCount ? afflictionGiverOf(afflictionWeapons, afflictionWeaponCount, weapon) : NULL;
    if (!g || weaponDamageType(weapon) != 12 || !customAfflictionDeclared(g->kind) || !afflictionUnitInUse(target) || !ensureAfflictionStore()) return;
    int giver = attacker >= 0 && attacker < UNIT_TABLE_MAX ? (short)G16(RVA_UNIT_PLAYER + (size_t)attacker * UNIT_SIZE) : AFFLICTION_NO_GIVER;
    putCustomAffliction(target, g->kind, afflictionGiverValue(g->kind, giver));
}

static void refuseUnknownSummons(const char *word, const char *mod, const char *owner, const char *name, const char *text) {
    for (const char *part = text; part;) {
        const char *end = strstr(part, SUMMON_PART_SEPARATOR);
        char summons[AFFLICTION_ACTION_TEXT_SIZE];
        snprintf(summons, sizeof summons, "%.*s", end ? (int)(end - part) : (int)sizeof summons - 1, part);
        const char *star = strchr(summons, '*'), *monster = star ? star + 1 : summons;
        if (monsterByName(monster) < 0) refuseC5mLine(word, mod, "unknown_monster", "%s=%.63s monster=%.63s text=%.120s", owner, name, monster, text);
        part = end ? end + sizeof SUMMON_PART_SEPARATOR - 1 : NULL;
    }
}

static void afflictionOutcomesAfterPass(int level) {
    if (level != 2) return;
    for (int i = 0; i < afflictionActionCount; i++) {
        const AfflictionAction *a = &afflictionActions[i];
        const CustomAffliction *kind = &customAfflictions[a->kind];
        int first = 0;
        while (afflictionActions[first].kind != a->kind || afflictionActions[first].mod != a->mod) first++;
        if (!afflictionGrowtimes[a->kind] && first == i)
            refuseC5mLine(AFFLICTION_ACTION_NAMES[a->word], spellModName(a->mod), "no_growtime", "name=%.63s cause=%s", kind->name,
                          strcmp(kind->mod, spellModName(a->mod)) ? kind->mod : "-");
        if (a->word == AFFLICTION_NEWUNITS || a->word == AFFLICTION_ADDSTRING)
            refuseUnknownSummons(AFFLICTION_ACTION_NAMES[a->word], spellModName(a->mod), "name", kind->name, a->text);
    }
    for (int i = 0; i < afflictionWeaponCount; i++) {
        const AfflictionGiver *g = &afflictionWeapons[i];
        if (weaponDamageType(g->record) != 12)
            refuseC5mLine("dmg", spellModName(g->mod), "dmgtype_changed", "weapon=%d name=%.63s dmgtype=%d", g->record,
                          customAfflictions[g->kind].name, weaponDamageType(g->record));
    }
}

static const char *afflictionEffectText(int weapon, const char *shown, char *out, size_t size) {
    if (!weaponGivesAffliction(weapon)) return shown;
    const AfflictionGiver *g = afflictionGiverOf(afflictionWeapons, afflictionWeaponCount, weapon);
    char chance[16] = "";
    if (g->chance < 100) snprintf(chance, sizeof chance, " (%d%%)", g->chance);
    int n = !shown[0] || !strcmp(shown, "nothing") ? 0 : snprintf(out, size, "%s, ", translatedText(shown));
    if (n < 0 || (size_t)n >= size) return shown;
    snprintf(out + n, size - (size_t)n, "%s%s", translatedText(customAfflictions[g->kind].name), chance);
    return out;
}

// ---- The turn start's step -----------------------------------------------------------------------
static void gameOutcomeDamage(int unit, int damage) {
    typedef u64 (*Fn)(u64, u64);
    ((Fn)siteEntry(SITE_DAMAGE_UNIT, GAME_PTR(RVA_DAMAGE_UNIT)))((u64)unit, (u64)damage);
    GAME_FN(void (*)(int), RVA_UNIT_FLUSH_CACHES)(unit);
}
static void gameOutcomeRemove(int unit) {
    typedef u64 (*Fn)(u64);
    ((Fn)siteEntry(SITE_REMOVE_UNIT, GAME_PTR(RVA_REMOVE_UNIT)))((u64)unit);
}
static int gameOutcomeSummon(int player, int x, int y, const char *monsters) {
    return GAME_FN(int (*)(int, int, int, const char *, int), RVA_SUMMON_STRING)(player, x, y, monsters, 100);
}
static void gameOutcomeMessage(int player, int x, int y, const char *title, const char *text) {
    ((AddMessageFn)(gameBase + RVA_ADD_MESSAGE))(-1, player, x, y, MESSAGE_KIND_SQUARE, 0, title, "%s", text);
}
static int gameOutcomeController(int player) { return PSLOT16(RVA_SLOT_CONTROLLER, player, 2); }
static void (*outcomeDamage)(int, int) = gameOutcomeDamage;
static void (*outcomeRemove)(int) = gameOutcomeRemove;
static int (*outcomeSummon)(int, int, int, const char *) = gameOutcomeSummon;
static void (*outcomeMessage)(int, int, int, const char *, const char *) = gameOutcomeMessage;
static int (*outcomeController)(int) = gameOutcomeController;

static int afflictionActionPlayer(const AfflictionAction *a, int giver, int holder, int x, int y) {
    if (a->number == -1) return MESSAGE_EVERY_HUMAN;
    if (a->number == -3) return squareInMap(x, y) ? (signed char)sightSquare(x, y)[SQUARE_OWNER] : -1;
    int player = a->number == -2 ? giver : a->number == -4 ? holder : a->number;
    if (a->word == AFFLICTION_MESSAGE) return player;
    return player < 0 || player >= playerSlotCount() || outcomeController(player) == CONTROLLER_REMOVED ? AFFLICTION_INDEPENDENTS : player;
}

static void endAfflictionGrowth(int unit, int k, int held) {
    size_t at = (size_t)unit * UNIT_SIZE;
    int x = G32(RVA_UNIT_X + at), y = G32(RVA_UNIT_X + 4 + at), holder = (short)G16(RVA_UNIT_PLAYER + at);
    int giver = unitAfflictionEntry(unit, k)->value - 1, made = 0;
    if (giver < 0 || giver >= playerSlotCount()) giver = AFFLICTION_NO_GIVER;
    cureCustomAffliction(unit, k);
    for (int i = 0; i < afflictionActionCount; i++) {
        const AfflictionAction *a = &afflictionActions[i];
        if (a->kind != k || a->word == AFFLICTION_ADDSTRING) continue;
        if (a->word == AFFLICTION_KILLUNIT) {
            if ((short)G16(RVA_UNIT_HP + at) < 1) continue;
            if (a->number >= AFFLICTION_REMOVES_UNIT) outcomeRemove(unit);
            else outcomeDamage(unit, a->number);
            continue;
        }
        int player = afflictionActionPlayer(a, giver, holder, x, y), texts = 1;
        if (player < 0 && player != MESSAGE_EVERY_HUMAN) continue;
        while (i + texts < afflictionActionCount && a[texts].word == AFFLICTION_ADDSTRING) texts++;
        if (a->word == AFFLICTION_NEWUNITS) made += outcomeSummon(player, x, y, a[texts > 1 ? afflictionRandom(texts) : 0].text);
        else outcomeMessage(player, x, y, textToDraw(customAfflictions[k].name), textToDraw(a->text));
    }
    writeLog("custom_affliction_grown", "unit=%d name=%.63s player=%d giver=%d x=%d y=%d held=%d units=%d hp=%d", unit, customAfflictions[k].name,
             holder, giver, x, y, held, made, (short)G16(RVA_UNIT_HP + at));
}

static int afflictionUpkeepUnit(int unit, int player) {
    size_t at = (size_t)unit * UNIT_SIZE;
    return afflictionUnitInUse(unit) && (short)G16(RVA_UNIT_PLAYER + at) == player && (short)G16(RVA_UNIT_HP + at) > 0 && G32(RVA_UNIT_X + at) >= 0;
}

static void runAfflictionItems(int player) {
    if (!afflictionItemCount || !ensureAfflictionStore()) return;
    for (int u = 0; u <= G32(RVA_UNIT_COUNT) && u < UNIT_TABLE_MAX; u++) {
        if (!afflictionUpkeepUnit(u, player)) continue;
        for (int p = 0; p < ITEM_POSITION_MAX; p++) {
            int item = unitItemAt(u, p);
            for (int i = 0; item >= 0 && i < afflictionItemCount; i++) {
                const AfflictionGiver *g = &afflictionItems[i];
                if (g->record != item || unitAfflictionEntry(u, g->kind)) continue;
                if (g->chance >= 100 || afflictionRandom(100) < g->chance) giveCustomAfflictionFrom(u, g->kind, player);
            }
        }
    }
}

static void runAfflictionGrowths(int player) {
    for (int k = 0; k < customAfflictionCount; k++) {
        int count = customAfflictions[k].holders;
        if (!afflictionGrowtimes[k] || !count || !customAfflictionDeclared(k)) continue;
        int *holders = malloc((size_t)count * sizeof *holders);
        if (!holders) {
            writeLogError("custom_affliction_growth_failed", "reason=out_of_memory name=%.63s holders=%d", customAfflictions[k].name, count);
            continue;
        }
        memcpy(holders, afflictionHolders[k], (size_t)count * sizeof *holders);
        qsort(holders, (size_t)count, sizeof *holders, compareUnitIndexes);
        for (int i = 0; i < count; i++) {
            const AfflictionEntry *e = afflictionUpkeepUnit(holders[i], player) ? unitAfflictionEntry(holders[i], k) : NULL;
            int held = e ? G32(RVA_TURN) - e->turn : 0;
            if (held >= 1 && held >= afflictionGrowtimes[k] + afflictionRandom(3) - 1) endAfflictionGrowth(holders[i], k, held);
        }
        free(holders);
    }
}

static u64 (*nextAfflictionUpkeep)(u64);
static u64 afflictionUpkeepHook(u64 player) {
    u64 result = nextAfflictionUpkeep(player);
    runAfflictionItems((int)player);
    runAfflictionGrowths((int)player);
    return result;
}

static int afflictionUpkeepState;
static int installAfflictionUpkeep(void) {
    if (afflictionUpkeepState) return afflictionUpkeepState > 0;
    int ok = wrapSite(SITE_PLAYER_TURN_UNIT_UPKEEP, (void *)afflictionUpkeepHook, (void **)&nextAfflictionUpkeep);
    afflictionUpkeepState = ok ? 1 : -1;
    writeInstallLog("affliction_upkeep_installed", ok, 1);
    return ok;
}
