#pragma once
#include <limits.h>

#define NEWSPELL_WORD         "newspell"
#define SELECTSPELL_WORD      "selectspell"
#define MATCHSPELLPATH_WORD   "matchspellpath"
#define SPELL_SLOT_NONE       (-2)
#define SPELL_ORDERED_SLOTS   800
#define SPELL_TABLE_SLOTS     SPELL_TABLE_RECORDS_GAME
#define MOD_SPELL_CAP         (SPELL_TABLE_SLOTS - 1 - VANILLA_SPELL_COUNT)
#define MOD_SPELL_CAP_MAX     (SPELL_TABLE_RECORDS_MOVED - 1 - VANILLA_SPELL_COUNT)
_Static_assert(MOD_SPELL_CAP_MAX == MOD_SPELL_TARGET, "the moved table has room for exactly the target");
#define SPELL_END_PATH        (-999)
#define SPELL_NAME_MAX        47
#define SPELL_LEVEL_MAX       3
#define WEAPON_NAME_MAX       63

#define SPELL_FLAG_BURNFOREST      0x01ULL
#define SPELL_FLAG_PRIORITYLEARN   0x02ULL
#define SPELL_FLAG_SLOWCAST        0x04ULL
#define SPELL_FLAG_NOTSEA          0x08ULL
#define SPELL_FLAG_HEALLIVINGARMY  0x10ULL
#define SPELL_FLAG_HEALHUMANARMY   0x20ULL
#define SPELL_FLAG_NOTUNDERGROUND  0x40ULL

typedef struct {
    const char *name;
    int path, level;
    int weapon;
    int unused;
    long long dmg;
    unsigned long long flags;
} SpellRecord;
_Static_assert(sizeof(SpellRecord) == SPELL_SIZE, "a spell record is SPELL_SIZE bytes");

static const char *const SPELL_BLOCK_ENDERS[] = {
    "newmonster", "selectmonster", "newclass", "selectclass", "newweapon", "selectweapon", "newritpow",
    "newritual", "selectritual", "newitem", "selectitem", "selectterr", "selectterrgroup",
    "newspellpath", "selectspellpath",
    SETTING_WORD, SETTING_PAGE_WORD, SETTING_HEADER_WORD, SELECT_SETTING_WORD, SELECT_SETTING_PAGE_WORD,
};

static void resetSpellPaths(const char *reason);
static int spellPathMadeAs(const char *name, int game);
static void dropHealArmyRules(int source, int record);
static int keepHealArmyRules(int slot);
static void putHealArmyRulesBack(int slot);
static int readContentOrigin(const char *kind, int id, int *creator, int *writer);
static void putContentOriginSpellBack(int spell, int creator, int writer);
enum { HEAL_ARMY_SPELL, HEAL_ARMY_MONSTER, HEAL_ARMY_ITEM };

static struct {
    int state;
    SpellRecord shippedEnd;
    SpellRecord shipped[VANILLA_SPELL_COUNT];
    unsigned char changed[VANILLA_SPELL_COUNT];
    int changedCount;
    int *selectMods;
    int selectModCount, selectModCapacity;
    int modSpells;
    int spellMods[MOD_SPELL_CAP_MAX];
    int writable;
    int lastLevel, lastMod;
    unsigned int passes;
    char **names;
    int nameCount, nameCapacity;
    int *nameHash;
    int nameHashSize;
} spellTable = {.lastMod = -1};

static int modSpellCap(void) { return spellTableRecords() - 1 - VANILLA_SPELL_COUNT; }

static struct {
    int open;
    int refused;
    int mod, line;
    int slot;
    int hasPath, hasLevel, hasWeapon;
    int badPath, badLevel, badWeapon;
    char name[SPELL_NAME_MAX + 1];
    SpellRecord record;
    int selects;
    long long offset;
    int lines, matched;
    struct { SpellRecord record; int changed, creator, writer; } before;
} spellBlock;

#define SPELL_PROBLEM_TEXT  140
#define SPELL_FILE_C5M      ".c5m"
#define SPELL_FILE_SIDECAR  SIDECAR_SUFFIX
typedef struct {
    char mod[MOD_NAME_MAX];
    int line;
    const char *file;
    char text[SPELL_PROBLEM_TEXT];
} SpellProblem;
static SpellProblem *spellProblems;
static int spellProblemCount, spellProblemCapacity;

static const char *spellModName(int mod);
static int consoleTakesLineProblem(const char *mod, int line, const char *text);
static int isRefusalLogOnly(const char *mod, int line);

static PRINTF_FORMAT(3, 4) void noteSpellProblem(int mod, int line, const char *fmt, ...) {
    if (mod < 0 || mod > G32(RVA_MOD_LAST_INDEX)) return;
    char problem[256];
    va_list console;
    va_start(console, fmt);
    vsnprintf(problem, sizeof problem, fmt, console);
    va_end(console);
    if (consoleTakesLineProblem(spellModName(mod), line, problem)) return;
    if (isRefusalLogOnly(spellModName(mod), line)) return;
    if (!growList((void **)&spellProblems, &spellProblemCapacity, spellProblemCount + 1, sizeof *spellProblems))
        return;
    SpellProblem *p = &spellProblems[spellProblemCount++];
    snprintf(p->mod, sizeof p->mod, "%s", spellModName(mod));
    p->line = line;
    p->file = !readingSidecarOf(mod) ? SPELL_FILE_C5M : includedLabelNow() >= 0 ? includeLabelText(includedLabelNow()) : SPELL_FILE_SIDECAR;
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(p->text, sizeof p->text, fmt, ap);
    va_end(ap);
}

static int (*spellFindWeapon)(const char *name);

static SpellRecord *spellSlot(int slot) {
    return (SpellRecord *)spellTableAddress() + slot;
}

static int shippedSpellTableReady(void) {
    if (spellTable.state) return spellTable.state > 0;
    static const SpellRecord empty;
    const SpellRecord *end = spellSlot(VANILLA_SPELL_COUNT);
    int ok = spellSlot(VANILLA_SPELL_COUNT - 1)->path != SPELL_END_PATH && end->path == SPELL_END_PATH;
    int bad = ok ? 0 : VANILLA_SPELL_COUNT;
    for (int s = VANILLA_SPELL_COUNT + 1; ok && s < spellTableRecords(); s++)
        if (memcmp(spellSlot(s), &empty, sizeof empty)) ok = 0, bad = s;
    if (!ok) {
        spellTable.state = -1;
        writeLogError("spell_table_unexpected", "reason=end_record_differs slot=%d end_path=%d", bad, end->path);
        return 0;
    }
    spellTable.shippedEnd = *end;
    memcpy(spellTable.shipped, spellSlot(0), sizeof spellTable.shipped);
    spellTable.state = 1;
    writeLog("spell_table_ready", "records=%d moved=%d mod_spell_cap=%d last_slot=%d", spellTableRecords(), spellTableMoved, modSpellCap(),
             VANILLA_SPELL_COUNT + modSpellCap() - 1);
    return 1;
}

static int spellTableWritable(void) {
#ifdef __APPLE__
    if (spellTableMoved) return 1;
    if (!spellTable.writable)
        spellTable.writable = makeGameDataWritable(spellSlot(0), (size_t)SPELL_TABLE_SLOTS * sizeof(SpellRecord))
                              ? 1 : -1;
    return spellTable.writable > 0;
#else
    return 1;
#endif
}

static unsigned int spellNameHash(const char *name) {
    unsigned int hash = 2166136261u;
    for (; *name; name++) hash = (hash ^ (unsigned char)*name) * 16777619u;
    return hash;
}

static int hashSpellName(int index) {
    if ((spellTable.nameCount + 1) * 2 > spellTable.nameHashSize) {
        int size = spellTable.nameHashSize ? spellTable.nameHashSize * 2 : 1024;
        int *grown = calloc((size_t)size, sizeof *grown);
        if (!grown) return 0;
        for (int i = 0; i < spellTable.nameHashSize; i++) {
            if (!spellTable.nameHash[i]) continue;
            unsigned int at = spellNameHash(spellTable.names[spellTable.nameHash[i] - 1]) & (unsigned)(size - 1);
            while (grown[at]) at = (at + 1) & (unsigned)(size - 1);
            grown[at] = spellTable.nameHash[i];
        }
        free(spellTable.nameHash);
        spellTable.nameHash = grown;
        spellTable.nameHashSize = size;
    }
    unsigned int at = spellNameHash(spellTable.names[index]) & (unsigned)(spellTable.nameHashSize - 1);
    while (spellTable.nameHash[at]) at = (at + 1) & (unsigned)(spellTable.nameHashSize - 1);
    spellTable.nameHash[at] = index + 1;
    return 1;
}

static const char *keptSpellName(const char *name) {
    if (spellTable.nameHashSize) {
        unsigned int at = spellNameHash(name) & (unsigned)(spellTable.nameHashSize - 1);
        for (; spellTable.nameHash[at]; at = (at + 1) & (unsigned)(spellTable.nameHashSize - 1))
            if (!strcmp(spellTable.names[spellTable.nameHash[at] - 1], name)) return spellTable.names[spellTable.nameHash[at] - 1];
    }
    if (!growList((void **)&spellTable.names, &spellTable.nameCapacity, spellTable.nameCount + 1, sizeof *spellTable.names))
        return NULL;
    char *copy = malloc(strlen(name) + 1);
    if (!copy) return NULL;
    strcpy(copy, name);
    spellTable.names[spellTable.nameCount] = copy;
    if (!hashSpellName(spellTable.nameCount)) {
        free(copy);
        return NULL;
    }
    return spellTable.names[spellTable.nameCount++];
}

static const char *spellModName(int mod) {
    return mod >= 0 && mod <= G32(RVA_MOD_LAST_INDEX) ? modName(mod) : "-";
}

static void finishSpellBlock(void) {
    if (!spellBlock.open) return;
    spellBlock.open = 0;
    if (spellBlock.slot == SPELL_SLOT_NONE) healArmyDropPending();
    if (spellBlock.refused || spellBlock.slot != SPELL_SLOT_NONE) return;
    const char *missing = !spellBlock.hasPath ? "no_path" : !spellBlock.hasLevel ? "no_level" : "no_weapon";
    int causeListed = !spellBlock.hasPath ? spellBlock.badPath : !spellBlock.hasLevel ? spellBlock.badLevel : spellBlock.badWeapon;
    refuseC5mLine(NEWSPELL_WORD, spellModName(spellBlock.mod), missing, "line=%d%s name=%s", spellBlock.line,
                  causeListed ? " cause=refused_line" : "", spellBlock.name);
    if (!causeListed)
        noteSpellProblem(spellBlock.mod, spellBlock.line, "No %s line for spell '%s'",
                         !spellBlock.hasPath ? "spellpath" : !spellBlock.hasLevel ? "level" : "weapon", spellBlock.name);
}

static void restoreShippedSpells(const char *reason) {
    finishSpellBlock();
    resetSpellPaths(reason);
    spellProblemCount = 0;
    tableLeftOut[LEFT_OUT_SPELLS].count = tableLeftOut[LEFT_OUT_SPELL_PATHS].count = 0;
    healArmyReset();
    spellTable.selectModCount = 0;
    if (!spellTable.modSpells && !spellTable.changedCount) return;
    int restored = spellTable.changedCount;
    for (int s = 0; s < VANILLA_SPELL_COUNT && spellTable.changedCount; s++) {
        if (!spellTable.changed[s]) continue;
        *spellSlot(s) = spellTable.shipped[s];
        spellTable.changed[s] = 0, spellTable.changedCount--;
        noteContentOriginSpellShipped(s);
    }
    *spellSlot(VANILLA_SPELL_COUNT) = spellTable.shippedEnd;
    memset(spellSlot(VANILLA_SPELL_COUNT + 1), 0, (size_t)spellTable.modSpells * sizeof(SpellRecord));
    writeLog("spells_reset", "removed=%d reason=%s restored=%d", spellTable.modSpells, reason, restored);
    spellTable.modSpells = 0;
}

static void storeSpell(void) {
    if (spellBlock.slot != SPELL_SLOT_NONE) {
        if (spellBlock.slot < VANILLA_SPELL_COUNT && !spellTable.changed[spellBlock.slot]) spellTable.changed[spellBlock.slot] = 1, spellTable.changedCount++;
        *spellSlot(spellBlock.slot) = spellBlock.record;
        noteContentOriginSpell(spellBlock.slot, spellBlock.mod, 0);
        return;
    }
    if (!spellBlock.hasPath || !spellBlock.hasLevel || !spellBlock.hasWeapon) return;
    const char *mod = spellModName(spellBlock.mod);
    const char *name = keptSpellName(spellBlock.name);
    const char *reason = !name ? "out_of_memory" : !spellTableWritable() ? "table_not_writable" : NULL;
    if (reason) {
        spellBlock.refused = 1;
        refuseC5mLine(NEWSPELL_WORD, mod, reason, "line=%d name=%s", spellBlock.line, spellBlock.name);
        noteSpellProblem(spellBlock.mod, spellBlock.line, "Spell '%s' not added", spellBlock.name);
        return;
    }
    int slot = VANILLA_SPELL_COUNT + spellTable.modSpells;
    spellBlock.record.name = name;
    *spellSlot(slot + 1) = spellTable.shippedEnd;
    *spellSlot(slot) = spellBlock.record;
    spellTable.spellMods[spellTable.modSpells++] = spellBlock.mod;
    noteContentOriginSpell(slot, spellBlock.mod, 1);
    spellBlock.slot = slot;
    healArmyBlockStored(slot);
    writeLog("spell_added", "mod=%s slot=%d name=%s path=%d level=%d weapon=%d dmg=%lld flags=0x%llx line=%d", mod, slot,
             name, spellBlock.record.path, spellBlock.record.level, spellBlock.record.weapon, spellBlock.record.dmg,
             spellBlock.record.flags, spellBlock.line);
}

// ---- Reading the lines ---------------------------------------------------------------------------
static int readSpellNumber(const char **p, long long *out) {
    skipSpaces(p);
    char *end;
    long long v = strtoll(*p, &end, 10);
    if (end == *p || (*end && *end != ' ' && *end != '\t' && *end != '"' && *end != '\r' && *end != '\n')) return 0;
    *out = v;
    *p = end;
    return 1;
}

static int readSpellQuoted(const char **p, char *out, size_t size) {
    skipSpaces(p);
    if (**p != '"') return -1;
    const char *start = *p + 1, *end = strchr(start, '"');
    if (!end) return -1;
    size_t len = (size_t)(end - start);
    *p = end + 1;
    if (!textDraws(start, len)) len = 0;
    snprintf(out, size, "%.*s", (int)(len < size ? len : size - 1), start);
    return len > INT_MAX ? INT_MAX : (int)len;
}

static int spellWordIs(const char *line, size_t len, const char *word) {
    return strlen(word) == len && !strncmp(line, word, len);
}

static int isSpellBlockEnder(const char *line, size_t len) {
    for (size_t i = 0; i < sizeof SPELL_BLOCK_ENDERS / sizeof SPELL_BLOCK_ENDERS[0]; i++)
        if (spellWordIs(line, len, SPELL_BLOCK_ENDERS[i])) return 1;
    return 0;
}

static int startsC5mBlock(const char *line, size_t len) {
    static const char *const OTHERS[] = {NEWSPELL_WORD, SELECTSPELL_WORD, "newplane", "newfaction", "selectfaction", "newnametype", "terrainart", "terrainlooks", "battlemap", "newaffliction", "selectaffliction",
                                         "selectcorpsetype", "selectnametype", "newvfx", "selectvfx"};
    if (isSpellBlockEnder(line, len)) return 1;
    for (size_t i = 0; i < sizeof OTHERS / sizeof OTHERS[0]; i++)
        if (spellWordIs(line, len, OTHERS[i])) return 1;
    return 0;
}

static int spellBlockTakes(const char *word, int mod, int level) {
    if (level != 2) return 0;
    if (!spellBlock.open) {
        refuseC5mLine(word, spellModName(mod), "no_spell_block", "line=%d", G32(RVA_MOD_LINE));
        noteSpellProblem(mod, G32(RVA_MOD_LINE), "%s only after newspell or selectspell", word);
        return 0;
    }
    return !spellBlock.refused;
}

static void clearParserCurrentRecords(void) {
    static const unsigned int CURRENT[] = {RVA_MONSTER_CURRENT, RVA_WEAPON_CURRENT, RVA_RITUAL_CURRENT, RVA_ITEM_CURRENT,
                                           RVA_CLASS_CURRENT, RVA_TERRAIN_CURRENT, RVA_TERRAIN_GROUP_CURRENT};
    for (size_t i = 0; i < sizeof CURRENT / sizeof CURRENT[0]; i++) G32(CURRENT[i]) = -1;
}

static void openSpellBlock(int mod) {
    finishSpellBlock();
    clearParserCurrentRecords();
    memset(&spellBlock, 0, sizeof spellBlock);
    spellBlock.open = 1;
    spellBlock.mod = mod;
    spellBlock.line = G32(RVA_MOD_LINE);
    spellBlock.slot = SPELL_SLOT_NONE;
}

static const char *newspellRefusal(int mod, int len) {
    if (mod < 0 || mod > G32(RVA_MOD_LAST_INDEX)) return "not_in_a_mod";
    if (len <= 0) return "no_name";
    if (len > SPELL_NAME_MAX) return "name_too_long";
    if (!shippedSpellTableReady()) return "table_unexpected";
    if (spellTable.modSpells >= modSpellCap()) return "no_free_slot";
    return NULL;
}

static void newspellLine(const char *args, int mod, int level) {
    if (level != 2) return;
    openSpellBlock(mod);
    const char *p = args;
    int len = readSpellQuoted(&p, spellBlock.name, sizeof spellBlock.name);
    const char *reason = newspellRefusal(mod, len);
    if (reason) {
        spellBlock.refused = 1;
        refuseC5mLine(NEWSPELL_WORD, spellModName(mod), reason, "line=%d text=%.80s spells=%d cap=%d", spellBlock.line, args,
                      spellTable.modSpells, modSpellCap());
        if (!strcmp(reason, "no_free_slot"))
            noteTableLeftOut(LEFT_OUT_SPELLS, spellModName(mod));
        else if (!strcmp(reason, "table_unexpected"))
            noteSpellProblem(mod, spellBlock.line, "Spells not available on this game version");
        else if (!strcmp(reason, "name_too_long"))
            noteSpellProblem(mod, spellBlock.line, "Spell name too long, %d characters at most", SPELL_NAME_MAX);
        else
            noteSpellProblem(mod, spellBlock.line, "newspell needs a name in quotes");
    }
}

static int spellByName(const char *name, long long offset) {
    for (int s = 0; spellSlot(s)->path != SPELL_END_PATH; s++)
        if (spellSlot(s)->name && !_stricmp(spellSlot(s)->name, name) && !offset--) return s;
    return -1;
}

static int spellByNameInPath(const char *name, int path, long long offset) {
    for (int s = 0; spellSlot(s)->path != SPELL_END_PATH; s++)
        if (spellSlot(s)->path == path && spellSlot(s)->name && !_stricmp(spellSlot(s)->name, name) && !offset--) return s;
    return -1;
}

static int keepSpellSelectMod(int mod) {
    for (int i = 0; i < spellTable.selectModCount; i++)
        if (spellTable.selectMods[i] == mod) return 1;
    if (!growList((void **)&spellTable.selectMods, &spellTable.selectModCapacity, spellTable.selectModCount + 1, sizeof *spellTable.selectMods))
        return 0;
    spellTable.selectMods[spellTable.selectModCount++] = mod;
    return 1;
}

static int openSelectedSpell(int slot) {
    if (!keepHealArmyRules(slot)) return 0;
    spellBlock.slot = slot;
    spellBlock.record = spellBlock.before.record = *spellSlot(slot);
    spellBlock.before.changed = slot < VANILLA_SPELL_COUNT && spellTable.changed[slot];
    readContentOrigin("spell", slot, &spellBlock.before.creator, &spellBlock.before.writer);
    spellBlock.hasPath = spellBlock.hasLevel = spellBlock.hasWeapon = 1;
    return 1;
}

static void refuseSelectedSpell(void) {
    int slot = spellBlock.slot;
    spellBlock.refused = 1;
    *spellSlot(slot) = spellBlock.before.record;
    if (slot < VANILLA_SPELL_COUNT && spellTable.changed[slot] && !spellBlock.before.changed) spellTable.changed[slot] = 0, spellTable.changedCount--;
    putHealArmyRulesBack(slot);
    putContentOriginSpellBack(slot, spellBlock.before.creator, spellBlock.before.writer);
}

static void matchspellpathLine(const char *args, int mod, int level) {
    if (!spellBlockTakes(MATCHSPELLPATH_WORD, mod, level)) return;
    int line = G32(RVA_MOD_LINE);
    if (!spellBlock.selects) {
        refuseC5mLine(MATCHSPELLPATH_WORD, spellModName(mod), "no_select", "line=%d name=%s", line, spellBlock.name);
        noteSpellProblem(mod, line, MATCHSPELLPATH_WORD " only after selectspell");
        return;
    }
    const char *p = args;
    char path[SPELL_NAME_MAX + 1] = "";
    int number = -1, slot = -1;
    const char *reason = matchPlaceProblem(spellBlock.lines, spellBlock.matched);
    if (!reason && (readSpellQuoted(&p, path, sizeof path) <= 0 || !isLineEnd(p))) reason = "bad_value";
    if (!reason && (number = spellPathMadeAs(path, 1)) < 0) reason = "unknown_path";
    if (!reason && (slot = spellByNameInPath(spellBlock.name, number, spellBlock.offset)) < 0) reason = "unknown_spell";
    if (!reason && !openSelectedSpell(slot)) reason = "out_of_memory";
    spellBlock.matched = 1;
    if (!reason) {
        writeLog("spell_matched", "mod=%s slot=%d name=%s path=%s line=%d", spellModName(mod), slot, spellBlock.record.name, path, line);
        return;
    }
    refuseSelectedSpell();
    refuseC5mLine(MATCHSPELLPATH_WORD, spellModName(mod), reason, "line=%d name=%s text=%.80s", line, spellBlock.name, args);
    if (!strcmp(reason, "match_not_first"))
        noteSpellProblem(mod, line, MATCHSPELLPATH_WORD " only right after selectspell");
    else if (!strcmp(reason, "second_match"))
        noteSpellProblem(mod, line, MATCHSPELLPATH_WORD " twice in one block");
    else if (!strcmp(reason, "bad_value"))
        noteSpellProblem(mod, line, MATCHSPELLPATH_WORD " needs a magic path's name in quotes");
    else if (!strcmp(reason, "unknown_path"))
        noteSpellProblem(mod, line, "No magic path called '%.40s'", path);
    else if (!strcmp(reason, "unknown_spell") && spellBlock.offset)
        noteSpellProblem(mod, line, "No spell called '%.47s' in magic path '%.40s' with offset %lld", spellBlock.name, path, spellBlock.offset);
    else if (!strcmp(reason, "unknown_spell"))
        noteSpellProblem(mod, line, "No spell called '%.47s' in magic path '%.40s'", spellBlock.name, path);
    else
        noteSpellProblem(mod, line, "Spell '%s' not changed", spellBlock.name);
}

static void matchmodInSpellBlock(const char *args, int mod) {
    refuseSelectedSpell();
    refuseC5mLine(MATCH_MOD_WORD, spellModName(mod), "wrong_match", "line=%d name=%s text=%.80s", G32(RVA_MOD_LINE), spellBlock.name, args);
    noteSpellProblem(mod, G32(RVA_MOD_LINE), "selectspell takes " MATCHSPELLPATH_WORD ", not " MATCH_MOD_WORD);
}

static void selectspellLine(const char *args, int mod, int level) {
    if (level != 2) return;
    openSpellBlock(mod);
    const char *p = args;
    long long offset = 0;
    int len = readSpellQuoted(&p, spellBlock.name, sizeof spellBlock.name), slot = -1;
    const char *reason = mod < 0 || mod > G32(RVA_MOD_LAST_INDEX) ? "not_in_a_mod" : len <= 0 ? "no_name" : len > SPELL_NAME_MAX ? "name_too_long" : NULL;
    skipSpaces(&p);
    if (!reason && *p == '"') reason = "use_matchspellpath";
    if (!reason && !isLineEnd(p) && (!readSpellNumber(&p, &offset) || offset < 0 || !isLineEnd(p))) reason = "bad_value";
    if (!reason && !shippedSpellTableReady()) reason = "table_unexpected";
    if (!reason && (slot = spellByName(spellBlock.name, offset)) < 0) reason = "unknown_spell";
    if (!reason && !spellTableWritable()) reason = "table_not_writable";
    if (!reason && (!keepSpellSelectMod(mod) || !openSelectedSpell(slot))) reason = "out_of_memory";
    if (reason) {
        spellBlock.refused = 1;
        refuseC5mLine(SELECTSPELL_WORD, spellModName(mod), reason, "line=%d text=%.80s", spellBlock.line, args);
        if (!strcmp(reason, "use_matchspellpath"))
            noteSpellProblem(mod, spellBlock.line, "Write on the next line: " MATCHSPELLPATH_WORD " %.60s", p);
        else if (!strcmp(reason, "unknown_spell") && offset)
            noteSpellProblem(mod, spellBlock.line, "No spell called '%.47s' with offset %lld", spellBlock.name, offset);
        else if (!strcmp(reason, "unknown_spell"))
            noteSpellProblem(mod, spellBlock.line, "No spell called '%.47s'", spellBlock.name);
        else if (!strcmp(reason, "name_too_long"))
            noteSpellProblem(mod, spellBlock.line, "Spell name too long, %d characters at most", SPELL_NAME_MAX);
        else if (!strcmp(reason, "bad_value"))
            noteSpellProblem(mod, spellBlock.line, "selectspell takes only a number, 0 or more, after the name");
        else if (!strcmp(reason, "no_name"))
            noteSpellProblem(mod, spellBlock.line, "selectspell needs a name in quotes");
        else if (!strcmp(reason, "table_unexpected"))
            noteSpellProblem(mod, spellBlock.line, "Spells not available on this game version");
        else
            noteSpellProblem(mod, spellBlock.line, "Spell '%s' not changed", spellBlock.name);
        return;
    }
    spellBlock.selects = 1, spellBlock.offset = offset;
    writeLog("spell_selected", "mod=%s slot=%d name=%s line=%d", spellModName(mod), slot, spellBlock.record.name, spellBlock.line);
}

static int spellKeepsShippedPlace(const char *word, int isPath, int mod) {
    int fixed = isPath && spellBlock.slot == 0;
    if (!fixed && (spellPathsExpanded || spellBlock.slot < 0 || spellBlock.slot >= SPELL_ORDERED_SLOTS)) return 0;
    refuseC5mLine(word, spellModName(mod), fixed ? "fixed_path" : "paths_not_expanded", "line=%d slot=%d name=%s", G32(RVA_MOD_LINE), spellBlock.slot,
                  spellBlock.record.name);
    noteSpellProblem(mod, G32(RVA_MOD_LINE), "No %s change for the game's own spell '%s'", word, spellBlock.record.name);
    return 1;
}

static void spellPathWordLine(const char *word, const char *args, int mod, int level) {
    if (!spellBlockTakes(word, mod, level)) return;
    if (spellKeepsShippedPlace(word, 1, mod)) return;
    long long path;
    const char *p = args;
    char name[SPELL_NAME_MAX + 1];
    skipSpaces(&p);
    if (*p == '"') {
        int found = readSpellQuoted(&p, name, sizeof name) > 0 ? spellPathMadeAs(name, 1) : -1;
        if (found < 0) {
            refuseC5mLine(word, spellModName(mod), "unknown_path", "line=%d text=%.40s", G32(RVA_MOD_LINE), args);
            noteSpellProblem(mod, G32(RVA_MOD_LINE), "No magic path called '%.40s'", name);
            spellBlock.badPath = 1;
            return;
        }
        spellBlock.record.path = found;
        spellBlock.hasPath = 1;
        storeSpell();
        return;
    }
    if (!readSpellNumber(&p, &path) || path < 0 || path >= spellPathCount()) {
        refuseC5mLine(word, spellModName(mod), "bad_path", "line=%d text=%.40s", G32(RVA_MOD_LINE), args);
        noteSpellProblem(mod, G32(RVA_MOD_LINE), "%s needs a magic path's name or number (0 to %d)", word, spellPathCount() - 1);
        spellBlock.badPath = 1;
        return;
    }
    spellBlock.record.path = (int)path;
    spellBlock.hasPath = 1;
    storeSpell();
}
static void spellpathLine(const char *args, int mod, int level) { spellPathWordLine("spellpath", args, mod, level); }
static void pathLine(const char *args, int mod, int level) { spellPathWordLine("path", args, mod, level); }

static void spellLevelLine(const char *args, int mod, int level) {
    if (!spellBlockTakes("level", mod, level)) return;
    if (spellKeepsShippedPlace("level", 0, mod)) return;
    long long spellLevel;
    const char *p = args;
    if (!readSpellNumber(&p, &spellLevel) || spellLevel < 1 || spellLevel > SPELL_LEVEL_MAX) {
        refuseC5mLine("level", spellModName(mod), "bad_level", "line=%d text=%.40s", G32(RVA_MOD_LINE), args);
        noteSpellProblem(mod, G32(RVA_MOD_LINE), "level needs 1, 2 or 3");
        spellBlock.badLevel = 1;
        return;
    }
    spellBlock.record.level = (int)spellLevel;
    spellBlock.hasLevel = 1;
    storeSpell();
}

static void weaponLine(const char *args, int mod, int level) {
    if (!spellBlockTakes("weapon", mod, level)) return;
    long long dmg, number = 0;
    char name[WEAPON_NAME_MAX + 1] = "";
    const char *p = args;
    int weapon = -1, len = 0;
    const char *reason = NULL;
    skipSpaces(&p);
    if (*p == '"') {
        len = readSpellQuoted(&p, name, sizeof name);
        if (len <= 0) reason = "bad_weapon";
        else if (len > WEAPON_NAME_MAX || (weapon = spellFindWeapon(name)) < 0) reason = "unknown_weapon";
        else if (!readSpellNumber(&p, &dmg)) reason = "bad_weapon";
    } else if (!readSpellNumber(&p, &dmg)) reason = "bad_weapon";
    else if ((len = readSpellQuoted(&p, name, sizeof name)) >= 0) {
        if (!len) reason = "bad_weapon";
        else if (len > WEAPON_NAME_MAX || (weapon = spellFindWeapon(name)) < 0) reason = "unknown_weapon";
    } else if (readSpellNumber(&p, &number)) {
        if (number < 0 || number >= tableRecords(TABLE_WEAPON) || !*(const char *)(tableAddress(TABLE_WEAPON) + (size_t)number * WEAPON_SIZE))
            reason = "unknown_weapon";
        else
            weapon = (int)number;
    } else {
        reason = "bad_weapon";
    }
    if (reason) {
        refuseC5mLine("weapon", spellModName(mod), reason, "line=%d text=%.80s", G32(RVA_MOD_LINE), args);
        if (!strcmp(reason, "bad_weapon"))
            noteSpellProblem(mod, G32(RVA_MOD_LINE), "weapon needs a damage number and a weapon");
        else if (name[0])
            noteSpellProblem(mod, G32(RVA_MOD_LINE), "No weapon called '%.40s'", name);
        else
            noteSpellProblem(mod, G32(RVA_MOD_LINE), "No weapon %lld", number);
        spellBlock.badWeapon = 1;
        return;
    }
    spellBlock.record.weapon = weapon;
    spellBlock.record.dmg = dmg;
    spellBlock.hasWeapon = 1;
    storeSpell();
}

static void spellFlagLine(const char *word, unsigned long long bit, int mod, int level) {
    if (!spellBlockTakes(word, mod, level)) return;
    spellBlock.record.flags |= bit;
    storeSpell();
}

static void clearspellLine(const char *args, int mod, int level) {
    if (!spellBlockTakes("clearspell", mod, level)) return;
    if (!isLineEnd(args)) {
        refuseC5mLine("clearspell", spellModName(mod), "bad_value", "line=%d text=%.40s", G32(RVA_MOD_LINE), args);
        noteSpellProblem(mod, G32(RVA_MOD_LINE), "clearspell takes nothing after it");
        return;
    }
    spellBlock.record.flags = 0;
    dropHealArmyRules(HEAL_ARMY_SPELL, spellBlock.slot);
    storeSpell();
}

static void slowcastLine(const char *args, int mod, int level) {
    (void)args;
    spellFlagLine("slowcast", SPELL_FLAG_SLOWCAST, mod, level);
}
static void notseaLine(const char *args, int mod, int level) {
    (void)args;
    spellFlagLine("notsea", SPELL_FLAG_NOTSEA, mod, level);
}
static void notundergroundLine(const char *args, int mod, int level) {
    (void)args;
    spellFlagLine("notunderground", SPELL_FLAG_NOTUNDERGROUND, mod, level);
}
static void prioritylearnLine(const char *args, int mod, int level) {
    (void)args;
    spellFlagLine("prioritylearn", SPELL_FLAG_PRIORITYLEARN, mod, level);
}
static void heallivingarmyLine(const char *args, int mod, int level) {
    (void)args;
    spellFlagLine("heallivingarmy", SPELL_FLAG_HEALLIVINGARMY, mod, level);
}
static void healhumanarmyLine(const char *args, int mod, int level) {
    (void)args;
    spellFlagLine("healhumanarmy", SPELL_FLAG_HEALHUMANARMY, mod, level);
}

static int spellLineHook(const char *line, size_t len, int mod, int level) {
    if (level != spellTable.lastLevel || mod != spellTable.lastMod) finishSpellBlock();
    if (level == 2 && spellTable.lastLevel != 2) {
        spellTable.passes++;
        restoreShippedSpells("mod_pass");
    }
    spellTable.lastLevel = level;
    spellTable.lastMod = mod;
    const char *args = line + len;
    while (*args == ' ' || *args == '\t') args++;
    spellBlock.lines += !spellWordIs(line, len, MATCHSPELLPATH_WORD);
    if (healArmyLineHook(line, len, args, mod, level)) return 1;
    if (!spellBlock.open) return 0;
    if (spellBlock.selects && !spellBlock.refused && level == 2 && spellWordIs(line, len, MATCH_MOD_WORD)) {
        matchmodInSpellBlock(args, mod);
        return 1;
    }
    if (spellWordIs(line, len, "level")) {
        spellLevelLine(args, mod, level);
        return 1;
    }
    if (spellWordIs(line, len, "burnforest")) {
        spellFlagLine("burnforest", SPELL_FLAG_BURNFOREST, mod, level);
        return 1;
    }
    if (isSpellBlockEnder(line, len)) finishSpellBlock();
    return 0;
}

static int finishSpellBlockAtEnd(int mod, int level) {
    (void)mod;
    if (level != 2 || !spellBlock.open) return 0;
    finishSpellBlock();
    return 1;
}

static int declinedSpellLine(const char *word, int mod, int level) {
    static int inBlock, blockMod, blockLevel;
    size_t len = strlen(word);
    if (mod != blockMod || level != blockLevel) inBlock = 0;
    blockMod = mod;
    blockLevel = level;
    if (spellWordIs(word, len, NEWSPELL_WORD) || spellWordIs(word, len, SELECTSPELL_WORD)) inBlock = 1;
    else if (isSpellBlockEnder(word, len) || isEndLine(word, len)) inBlock = 0;
    return inBlock && (spellWordIs(word, len, "level") || spellWordIs(word, len, "burnforest"));
}

static unsigned int spellPassCount(void) { return spellTable.passes; }

static void dropSpellsOfDisabledMods(void);

static void spellsAfterModsScreen(unsigned int passesBefore) {
#ifdef __APPLE__
    (void)passesBefore;
    dropSpellsOfDisabledMods();
#else
    spellsAfterPass(2, passesBefore);
#endif
}

static void spellsAfterPass(int level, unsigned int passesBefore) {
    finishSpellBlock();
    if (level == 2 && spellTable.passes == passesBefore) restoreShippedSpells("no_mods");
}

static void dropSpellsOfDisabledMods(void) {
    finishSpellBlock();
    for (int i = 0; i < spellTable.modSpells; i++)
        if (!modEnabled(spellTable.spellMods[i])) {
            restoreShippedSpells("mod_off");
            return;
        }
    for (int i = 0; i < spellTable.selectModCount; i++)
        if (!modEnabled(spellTable.selectMods[i])) {
            restoreShippedSpells("mod_off");
            return;
        }
}

static void spellWordsInit(void) {
    spellFindWeapon = GAME_FN(int (*)(const char *), RVA_FIND_WEAPON);
    int words = apiAddModCommand("newspell", newspellLine) + apiAddModCommand("spellpath", spellpathLine) + apiAddModCommand("path", pathLine) +
                apiAddModCommand("weapon", weaponLine) + apiAddModCommand("slowcast", slowcastLine) +
                apiAddModCommand("notsea", notseaLine) + apiAddModCommand("notunderground", notundergroundLine) +
                apiAddModCommand("prioritylearn", prioritylearnLine) + apiAddModCommand("heallivingarmy", heallivingarmyLine) +
                apiAddModCommand("healhumanarmy", healhumanarmyLine) + apiAddModCommand("selectspell", selectspellLine) +
                apiAddModCommand("clearspell", clearspellLine) + apiAddModCommand("matchspellpath", matchspellpathLine);
    writeResultLog(words == 13, "spell_words_installed", "words=%d of 13", words);
}
