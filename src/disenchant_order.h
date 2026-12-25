#pragma once

#define DISENCHANT_WORD         "disenchant"
#define DISENCHANT_NAME_WORD    "disenchantname"
#define DISENCHANTABLE_WORD     "disenchantable"
#define DISENCHANT_ABILITY      0x7f03
#define DISENCHANT_AP           3
#define DISENCHANT_ICON         147
#define DISENCHANT_NAME_LETTERS 16
#define DISENCHANT_NAME_SIZE    (DISENCHANT_NAME_LETTERS * 4 + 1)
#define DISENCHANT_NAME_DEFAULT "Disenchant"
#define DISENCHANT_TIP          "Remove all enemy enchantments at this location."
#define DISENCHANT_MARKED_TIP   "Remove enemy enchantments at this location."
#define DISENCHANT_TEXT_SIZE    512

typedef enum { DISENCHANT_DONE, DISENCHANT_NO_ORDER, DISENCHANT_NO_AP, DISENCHANT_NOT_NOW, DISENCHANT_NOTHING_HERE } DisenchantResult;

// ---- The words ------------------------------------------------------------------------------------
typedef enum { DISENCHANT_OF_MONSTER, DISENCHANT_OF_ITEM, DISENCHANT_OF_RITUAL, DISENCHANT_MARK } DisenchantHolder;

typedef struct {
    int holder, record, line;
    char mod[64], name[DISENCHANT_NAME_SIZE];
} DisenchantName;
static DisenchantName *disenchantNames;
static int disenchantNameCount, disenchantNameCapacity;

static DisenchantName *disenchantNameOf(int holder, int record) {
    for (int i = 0; i < disenchantNameCount; i++)
        if (disenchantNames[i].holder == holder && disenchantNames[i].record == record) return &disenchantNames[i];
    return NULL;
}

static int setDisenchantName(int holder, int record, const char *name, const char *mod, int line) {
    DisenchantName *n = disenchantNameOf(holder, record);
    if (!n) {
        if (!growList((void **)&disenchantNames, &disenchantNameCapacity, disenchantNameCount + 1, sizeof *disenchantNames)) return 0;
        n = &disenchantNames[disenchantNameCount++];
        n->holder = holder, n->record = record;
    }
    n->line = line;
    snprintf(n->mod, sizeof n->mod, "%.63s", mod);
    snprintf(n->name, sizeof n->name, "%.*s", DISENCHANT_NAME_SIZE - 1, name);
    return 1;
}

static void clearDisenchantName(int holder, int record) {
    DisenchantName *n = disenchantNameOf(holder, record);
    if (n) *n = disenchantNames[--disenchantNameCount];
}

static int copyDisenchantName(int holder, int source, int target) {
    clearDisenchantName(holder, target);
    const DisenchantName *from = disenchantNameOf(holder, source);
    if (!from) return 1;
    const DisenchantName copy = *from;
    return setDisenchantName(holder, target, copy.name, copy.mod, copy.line);
}

static int copyDisenchantRitual(int source, int target) {
    return copyDisenchantName(DISENCHANT_MARK, source, target) & copyDisenchantName(DISENCHANT_OF_RITUAL, source, target);
}

static void disenchantNamesBeforePass(int level) {
    if (level == 2) disenchantNameCount = 0;
}

static int countTextLetters(const char *text) {
    int n = 0;
    for (; *text; text++) n += ((unsigned char)*text & 0xc0) != 0x80;
    return n;
}

static void disenchantLine(const char *args, int mod, int level) {
    abilityWordLine(DISENCHANT_WORD, DISENCHANT_ABILITY, ABILITY_WORD_ALONE, args, mod, level);
}

static void disenchantnameLine(const char *args, int mod, int level) {
    if (level != 2) return;
    int line = G32(RVA_MOD_LINE), monster = G32(RVA_MONSTER_CURRENT), item = G32(RVA_ITEM_CURRENT), ritual = G32(RVA_RITUAL_CURRENT);
    int holder = monsterRecord(monster) ? DISENCHANT_OF_MONSTER : item >= 0 && item < tableRecords(TABLE_ITEM) ? DISENCHANT_OF_ITEM
               : ritual >= 0 && ritual < ritualSlotCount() ? DISENCHANT_OF_RITUAL : -1;
    int record = holder == DISENCHANT_OF_MONSTER ? monster : holder == DISENCHANT_OF_ITEM ? item : ritual;
    char name[256] = "";
    const char *p = args;
    int length = readSpellQuoted(&p, name, sizeof name);
    const char *reason = holder < 0 ? "no_monster_item_or_ritual"
                       : length <= 0 ? "no_name"
                       : length >= (int)sizeof name || countTextLetters(name) > DISENCHANT_NAME_LETTERS ? "name_too_long"
                       : !isLineEnd(p) ? "trailing_text"
                       : !setDisenchantName(holder, record, name, spellModName(mod), line) ? "out_of_memory" : NULL;
    if (reason) refuseC5mLine(DISENCHANT_NAME_WORD, spellModName(mod), reason, "line=%d max=%d text=%.80s", line, DISENCHANT_NAME_LETTERS, args);
}

static void disenchantableLine(const char *args, int mod, int level) {
    if (level != 2) return;
    const char *p = args, *m = spellModName(mod);
    long long on = 1;
    int line = G32(RVA_MOD_LINE), ritual = enchantLineRitual(DISENCHANTABLE_WORD, m);
    if (ritual < 0) return;
    skipSpaces(&p);
    const char *reason = !isLineEnd(p) && (!readSpellNumber(&p, &on) || !isLineEnd(p) || on < 0 || on > 1) ? "bad_value"
                       : on && !setDisenchantName(DISENCHANT_MARK, ritual, "", m, line) ? "out_of_memory" : NULL;
    if (reason) refuseC5mLine(DISENCHANTABLE_WORD, m, reason, "line=%d text=%.60s min=0 max=1", line, args);
    else if (!on) clearDisenchantName(DISENCHANT_MARK, ritual);
}

static int isEnchantingRitual(int ritual) {
    for (int s = 0; s < RITUAL_FX_MAX; s++) {
        long long id = ritualWordEffect(ritualWordRecord(ritual), s)[0];
        if (!id) return 0;
        if (isEnchantMaker(id)) return 1;
    }
    return 0;
}

static void disenchantWordsAfterPass(int level) {
    if (level != 2) return;
    for (int i = 0; i < disenchantNameCount; i++) {
        const DisenchantName *n = &disenchantNames[i];
        const char *reason = n->holder == DISENCHANT_MARK && !isEnchantingRitual(n->record) ? "no_squareench"
                           : n->holder == DISENCHANT_OF_RITUAL && !disenchantNameOf(DISENCHANT_MARK, n->record) ? "no_disenchantable" : NULL;
        if (reason)
            writeLogWarning("enchant_effect_idle", "word=%s mod=%s line=%d ritual=%.48s reason=%s",
                            n->holder == DISENCHANT_MARK ? DISENCHANTABLE_WORD : DISENCHANT_NAME_WORD, n->mod, n->line,
                            (const char *)ritualWordRecord(n->record), reason);
    }
}

// ---- The order ------------------------------------------------------------------------------------
static int (*disenchantAbility)(int unit, int ability, int add);
static int (*disenchantApLeft)(int commander);
static int (*disenchantMayAct)(int commander);
static void (*disenchantSpendAp)(int commander, int army, int points);
static void (*disenchantFlush)(int commander);
static int (*disenchantRemove)(int owner, int kind, int x, int y);
static void (*disenchantResetIncomes)(void);
static int (*disenchantBox)(const char *title, const char *text);

static int disenchantUnitOf(int commander) {
    int inUse = commander >= 0 && commander <= G32(RVA_LAST_COMMANDER) && commander < COMMANDER_TABLE_MAX;
    int unit = inUse ? livingCommanderUnit(commander) : -1;
    return unit <= G32(RVA_UNIT_COUNT) ? unit : -1;
}

static int hasDisenchantOrder(int unit) { return unit >= 0 && disenchantAbility(unit, DISENCHANT_ABILITY, 1) > 0; }

static const char *disenchantUnitName(int unit) {
    const DisenchantName *n = disenchantNameOf(DISENCHANT_OF_MONSTER, (short)G16(RVA_UNIT_MONSTER + (size_t)unit * UNIT_SIZE));
    for (int i = 0; !n && i < ITEM_POSITION_MAX; i++) {
        int item = unitItemAt(unit, i);
        if (item >= 0) n = disenchantNameOf(DISENCHANT_OF_ITEM, item);
    }
    return n ? n->name : DISENCHANT_NAME_DEFAULT;
}

static const unsigned char *enemyEnchantAt(int i, int player, int x, int y) {
    const unsigned char *e = gameBase + RVA_ENCHANTS + (size_t)i * ENCHANT_SIZE;
    if (*(const int *)(e + ENCHANT_KIND) <= 0 || *(const int *)(e + ENCHANT_X) != x || *(const int *)(e + ENCHANT_Y) != y) return NULL;
    return playerSameTeam(player, *(const int *)(e + ENCHANT_OWNER)) ? NULL : e;
}

static int lastEnchant(void) {
    int last = G32(RVA_LAST_ENCHANT);
    return last < ENCHANTS_MAX ? last : ENCHANTS_MAX - 1;
}

static int countEnemyEnchants(int player, int x, int y) {
    int n = 0;
    for (int i = 0; i <= lastEnchant(); i++) n += enemyEnchantAt(i, player, x, y) != NULL;
    return n;
}

static int hasTeamEnchant(int player, int kind, int x, int y) {
    for (int i = 0; i <= lastEnchant(); i++) {
        const unsigned char *e = gameBase + RVA_ENCHANTS + (size_t)i * ENCHANT_SIZE;
        if (*(const int *)(e + ENCHANT_KIND) == kind && *(const int *)(e + ENCHANT_X) == x && *(const int *)(e + ENCHANT_Y) == y &&
            playerSameTeam(player, *(const int *)(e + ENCHANT_OWNER)))
            return 1;
    }
    return 0;
}

static const char *enemyEnchantName(const unsigned char *e) {
    int ritual = *(const int *)(e + ENCHANT_RITUAL);
    if (ritual <= 0 || ritual >= ritualSlotCount()) return "";
    const unsigned char *record = gameBase + ritualTableRva() + (size_t)ritual * RITUAL_SIZE;
    for (int s = 0; s < RITUAL_FX_MAX && ritualFxId(record, s); s++)
        if (ritualFxId(record, s) == RITUAL_FX_ENCH_HIDDEN && ritualFxValue(record, s) > 0) return "";
    return (const char *)record;
}

static const unsigned char *disenchantTarget(int i, int player, int x, int y, int markedOnly) {
    const unsigned char *e = enemyEnchantAt(i, player, x, y);
    if (!e || (markedOnly && !disenchantNameOf(DISENCHANT_MARK, *(const int *)(e + ENCHANT_RITUAL)))) return NULL;
    return *(const int *)(e + ENCHANT_OWNER) < 0 && hasTeamEnchant(player, *(const int *)(e + ENCHANT_KIND), x, y) ? NULL : e;
}

static const char *markedEnchantsName(int unit) {
    if (unit < 0) return NULL;
    size_t at = (size_t)unit * UNIT_SIZE;
    int x = G32(RVA_UNIT_X + at), y = G32(RVA_UNIT_X + 4 + at), player = (short)G16(RVA_UNIT_PLAYER + at);
    const char *shared = NULL;
    if (player < 0 || x < 0 || y < 0) return NULL;
    for (int i = 0; i <= lastEnchant(); i++) {
        const unsigned char *e = disenchantTarget(i, player, x, y, 1);
        if (!e) continue;
        const DisenchantName *n = disenchantNameOf(DISENCHANT_OF_RITUAL, *(const int *)(e + ENCHANT_RITUAL));
        const char *name = n ? n->name : DISENCHANT_NAME_DEFAULT;
        if (shared && strcmp(shared, name)) return DISENCHANT_NAME_DEFAULT;
        shared = name;
    }
    return shared;
}

static int removeEnemyEnchants(int player, int x, int y, int markedOnly, char *names, size_t size) {
    int before = countEnemyEnchants(player, x, y);
    size_t used = 0;
    names[0] = 0;
    for (int i = 0; i <= lastEnchant(); i++) {
        const unsigned char *e = disenchantTarget(i, player, x, y, markedOnly);
        if (!e) continue;
        int owner = *(const int *)(e + ENCHANT_OWNER), kind = *(const int *)(e + ENCHANT_KIND);
        const char *name = enemyEnchantName(e);
        if (disenchantRemove(owner < 0 ? -1 : owner, kind, x, y) < 0) continue;
        appendText(names, size, &used, "%s%.*s", used ? "\n" : "", RITUAL_NAME_SIZE, name[0] ? name : "Enchantment");
    }
    return before - countEnemyEnchants(player, x, y);
}

static DisenchantResult orderDisenchant(int commander, const char *by, char *names, size_t size) {
    int unit = disenchantUnitOf(commander), markedOnly = !hasDisenchantOrder(unit);
    names[0] = 0;
    if (markedOnly && !markedEnchantsName(unit)) return DISENCHANT_NO_ORDER;
    if (disenchantApLeft(commander) < 1) return DISENCHANT_NO_AP;
    if (!disenchantMayAct(commander)) return DISENCHANT_NOT_NOW;
    size_t at = (size_t)unit * UNIT_SIZE;
    int x = G32(RVA_UNIT_X + at), y = G32(RVA_UNIT_X + 4 + at), player = (short)G16(RVA_UNIT_PLAYER + at);
    if (player < 0 || x < 0 || y < 0) return DISENCHANT_NOT_NOW;
    int removed = removeEnemyEnchants(player, x, y, markedOnly, names, size);
    if (removed < 1) return DISENCHANT_NOTHING_HERE;
    disenchantSpendAp(commander, 0, DISENCHANT_AP);
    disenchantFlush(commander);
    disenchantResetIncomes();
    writeLog("disenchant_order", "by=%s commander=%d unit=%d player=%d x=%d y=%d removed=%d left=%d marked_only=%d", by, commander, unit, player, x, y,
             removed, countEnemyEnchants(player, x, y), markedOnly);
    return DISENCHANT_DONE;
}

// ---- The commander panel --------------------------------------------------------------------------
static const char *disenchantPanelLabel(void) {
    int unit = disenchantUnitOf(G32(RVA_SELECTED_COMMANDER));
    return hasDisenchantOrder(unit) ? disenchantUnitName(unit) : NULL;
}

static const char *disenchantMarkedPanelLabel(void) {
    int unit = disenchantUnitOf(G32(RVA_SELECTED_COMMANDER));
    return hasDisenchantOrder(unit) ? NULL : markedEnchantsName(unit);
}

static void disenchantPanelClick(void) {
    int commander = G32(RVA_SELECTED_COMMANDER);
    const char *name = disenchantPanelLabel();
    if (!name) name = disenchantMarkedPanelLabel();
    if (!name) return;
    char names[DISENCHANT_TEXT_SIZE], text[DISENCHANT_TEXT_SIZE + 32];
    switch (orderDisenchant(commander, "human", names, sizeof names)) {
        case DISENCHANT_DONE: snprintf(text, sizeof text, "Removed:\n%s", names); break;
        case DISENCHANT_NO_AP: snprintf(text, sizeof text, "No action points left"); break;
        case DISENCHANT_NOTHING_HERE: snprintf(text, sizeof text, "No enemy enchantments here"); break;
        default: snprintf(text, sizeof text, "Not possible at the moment"); break;
    }
    disenchantBox(name, text);
}

// ---- The AI ---------------------------------------------------------------------------------------
static void disenchantAiRoutine(int commander) {
    char names[DISENCHANT_TEXT_SIZE];
    orderDisenchant(commander, "ai", names, sizeof names);
    GAME_FN(void (*)(int), RVA_AI_COMMANDER_ROUTINE)(commander);
}

static void disenchantOrderInit(void) {
    static const struct { unsigned int callRva; const char *name; } CALLS[] = {
        {RVA_AI_COMMANDER_ROUTINE_CALL, "ai_disenchant"}, {RVA_AI_COMMANDER_ROUTINE_CALL_2, "ai_disenchant_step"},
    };
    disenchantAbility = unitAbilityTotal;
    disenchantApLeft = GAME_FN(int (*)(int), RVA_COMMANDER_AP_LEFT);
    disenchantMayAct = GAME_FN(int (*)(int), RVA_COMMANDER_MAY_ACT);
    disenchantSpendAp = GAME_FN(void (*)(int, int, int), RVA_COMMANDER_ADD_AP_USED);
    disenchantFlush = GAME_FN(void (*)(int), RVA_FLUSH_COMMANDER_CACHES);
    disenchantRemove = GAME_FN(int (*)(int, int, int, int), RVA_REMOVE_ENCHANT);
    disenchantResetIncomes = GAME_FN(void (*)(void), RVA_RESET_INCOME_CACHES);
    disenchantBox = okBox;
    int words = apiAddModCommand("disenchant", disenchantLine) + apiAddModCommand("disenchantname", disenchantnameLine) +
                apiAddModCommand("disenchantable", disenchantableLine), ai = 0;
    int lines = (addOwnCommanderLine(disenchantPanelLabel, disenchantPanelClick, DISENCHANT_TIP, DISENCHANT_ICON) >= 0) +
                (addOwnCommanderLine(disenchantMarkedPanelLabel, disenchantPanelClick, DISENCHANT_MARKED_TIP, DISENCHANT_ICON) >= 0);
    for (int i = 0; i < 2; i++)
        ai += pointCustomPlaneCall(CALLS[i].callRva, RVA_AI_COMMANDER_ROUTINE, (void *)disenchantAiRoutine, CALLS[i].name);
    writeResultLog(words == 3 && lines == 2 && ai == 2, "disenchant_order_installed", "words=%d of 3 lines=%d of 2 ai=%d of 2", words, lines, ai);
}
