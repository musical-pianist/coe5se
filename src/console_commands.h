// ---- .c5m lines in the console -----------------------------------------------------------------------
#pragma once

#define CONSOLE_COMMAND_FILE     "Console"
#define CONSOLE_FILE_ID          0xffffffffu
#define CONSOLE_LINE_TEXTS       4
#define CONSOLE_LINE_NUMBERS     8
#define CONSOLE_CLOSE_NAMES      5
#define CONSOLE_NAME_LETTERS     48
#define CONSOLE_COMMAND_LINE_MAX 50000

enum {
    CONSOLE_SAY_NOTHING_SELECTED, CONSOLE_SAY_WRONG_KIND, CONSOLE_SAY_NEEDS_NUMBER, CONSOLE_SAY_NEEDS_NAME, CONSOLE_SAY_NO_SUCH,
    CONSOLE_SAY_CLOSEST, CONSOLE_SAY_TOOK_FIRST, CONSOLE_SAY_TOOK_FIRST_MONSTER, CONSOLE_SAY_CHANGED, CONSOLE_SAY_UNCHANGED, CONSOLE_SAY_OUT_OF_RANGE,
    CONSOLE_SAY_WEAPON_NAME, CONSOLE_SAY_WEAPON_LOOP, CONSOLE_SAY_LEVEL,
    CONSOLE_SAY_NO_ROOM, CONSOLE_SAY_NEXT_TURN, CONSOLE_SAY_NEXT_GAME, CONSOLE_SAY_NO_WORD, CONSOLE_SAY_LINE,
    CONSOLE_SAY_NOT_RUN, CONSOLE_SAY_FILE, CONSOLE_SAY_NOT_A_FONT, CONSOLE_SAY_NOT_A_MAP, CONSOLE_SAY_FILE_LINE, CONSOLE_SAY_IN_EVENT, CONSOLE_SAY_FILE_ONLY, CONSOLE_SAY_SETTING, CONSOLE_SAY_NEW_SLOT,
    CONSOLE_SAY_LANGUAGE, CONSOLE_SAY_DATA_CAP, CONSOLE_SAY_NO_EFFECT, CONSOLE_SAY_NEEDS_MOD, CONSOLE_SAY_INCLUDED, CONSOLE_SAY_NO_ENDEVENT, CONSOLE_SAY_NEEDS_GAME, CONSOLE_SAY_AT_END, CONSOLE_SAY_NO_OFFER,
    CONSOLE_SAY_NEEDS_CLASS, CONSOLE_SAY_EVENT_RAN, CONSOLE_SAY_EVENT_HELD, CONSOLE_SAY_NO_NEXT, CONSOLE_SAY_IN_BATTLE, CONSOLE_SAY_GONE, CONSOLE_SAY_SAVE_GONE, CONSOLE_SAY_SAVE_MADE_GONE,
    CONSOLE_SAY_NOT_SAVED, CONSOLE_SAY_NEEDS_SIGN, CONSOLE_SAY_STOPPED, CONSOLE_SAY_COMMAND_OFF, CONSOLE_SAY_NETWORK, CONSOLE_SAY_BUSY, CONSOLE_SAY_NO_MOD,
    CONSOLE_SAY_NO_BLOCK, CONSOLE_SAY_NEEDS_RECNAME, CONSOLE_SAY_NEEDS_UNITS, CONSOLE_SAY_TOO_LONG, CONSOLE_SAYS
};
static const char *const CONSOLE_COMMAND_TEXTS[CONSOLE_SAYS] = {
    [CONSOLE_SAY_NOTHING_SELECTED] = "%s: nothing selected",
    [CONSOLE_SAY_WRONG_KIND] = "%s: no %s command",
    [CONSOLE_SAY_NEEDS_NUMBER] = "%s: needs a number",
    [CONSOLE_SAY_NEEDS_NAME] = "%s: needs text in quotes",
    [CONSOLE_SAY_NO_SUCH] = "No %s called: %s",
    [CONSOLE_SAY_CLOSEST] = "Closest: %s",
    [CONSOLE_SAY_TOOK_FIRST] = "%d with this name, first one selected",
    [CONSOLE_SAY_TOOK_FIRST_MONSTER] = "%d with this name, first one selected (second: \"1:%s\")",
    [CONSOLE_SAY_CHANGED] = "%s: %s -> %s",
    [CONSOLE_SAY_UNCHANGED] = "%s: %s, no change",
    [CONSOLE_SAY_OUT_OF_RANGE] = "%s: value out of range",
    [CONSOLE_SAY_WEAPON_NAME] = "%s: only for a weapon named \"%s...\"",
    [CONSOLE_SAY_WEAPON_LOOP] = "%s: weapon loop, or more than 11 weapons in a row (3 for a death explosion)",
    [CONSOLE_SAY_LEVEL] = "%s: a level past 3 needs free or nostart",
    [CONSOLE_SAY_NO_ROOM] = "%s: no room left",
    [CONSOLE_SAY_NEXT_TURN] = "%s: seen from the next turn",
    [CONSOLE_SAY_NEXT_GAME] = "%s: used as a new game starts, typed on the main menu",
    [CONSOLE_SAY_NO_WORD] = "mod command '%s' did nothing",
    [CONSOLE_SAY_LINE] = "Line %d: %s",
    [CONSOLE_SAY_NOT_RUN] = "Lines not run: %d",
    [CONSOLE_SAY_FILE_LINE] = "%s line %d: %s",
    [CONSOLE_SAY_FILE] = "%s: %s",
    [CONSOLE_SAY_NOT_A_FONT] = "%s: not a font: %s",
    [CONSOLE_SAY_NOT_A_MAP] = "%s: no mapsize in %s",
    [CONSOLE_SAY_IN_EVENT] = "%s: only inside an event",
    [CONSOLE_SAY_FILE_ONLY] = "%s: only in a mod's file, read for the Mods screen",
    [CONSOLE_SAY_SETTING] = "%s: only in a mod's settings",
    [CONSOLE_SAY_NEW_SLOT] = "%s: only in a mod's file, no save loads without it",
    [CONSOLE_SAY_LANGUAGE] = "%s: only in a mod's file, typed lines run in every language",
    [CONSOLE_SAY_DATA_CAP] = "%s: only in a mod's file, read again at every load",
    [CONSOLE_SAY_NO_EFFECT] = "%s: changes nothing",
    [CONSOLE_SAY_NEEDS_MOD] = "%s: needs a mod's folder (/mod <name>)",
    [CONSOLE_SAY_INCLUDED] = "%s: not in an included file",
    [CONSOLE_SAY_NO_ENDEVENT] = "Missing endevent",
    [CONSOLE_SAY_NEEDS_GAME] = "%s: only in a game",
    [CONSOLE_SAY_AT_END] = "%s: used after its end line",
    [CONSOLE_SAY_NO_OFFER] = "%s: no offer above it",
    [CONSOLE_SAY_NEEDS_CLASS] = "%s: needs a selected class",
    [CONSOLE_SAY_EVENT_RAN] = "Event run once",
    [CONSOLE_SAY_EVENT_HELD] = "Event not run, a condition failed",
    [CONSOLE_SAY_NO_NEXT] = "%s: no next %s",
    [CONSOLE_SAY_IN_BATTLE] = "%s: not during a battle",
    [CONSOLE_SAY_GONE] = "Typed changes undone, mods read again",
    [CONSOLE_SAY_SAVE_GONE] = "Typed changes in this save, undone: %d",
    [CONSOLE_SAY_SAVE_MADE_GONE] = "Made in the console, gone from this save: %s",
    [CONSOLE_SAY_NOT_SAVED] = "Not kept in a save: %s",
    [CONSOLE_SAY_NEEDS_SIGN] = "%s: needs +, -, = or $ before the name",
    [CONSOLE_SAY_STOPPED] = "%s: script stopped: %s",
    [CONSOLE_SAY_COMMAND_OFF] = "%s: script stopped, command off",
    [CONSOLE_SAY_NETWORK] = "Mod commands not available in network games",
    [CONSOLE_SAY_BUSY] = "Mods being read, line not run",
    [CONSOLE_SAY_NO_MOD] = "No mod named %s",
    [CONSOLE_SAY_NO_BLOCK] = "end: nothing open",
    [CONSOLE_SAY_NEEDS_RECNAME] = "%s: offer of %s needs a recname, sells its own units alone until then",
    [CONSOLE_SAY_NEEDS_UNITS] = "%s: offer of %s needs recxunits or recxcom; selling base offer",
    [CONSOLE_SAY_TOO_LONG] = "Line too long",
};
static const char *const CONSOLE_KIND_TEXTS[CONSOLE_NAME_KINDS] = {
    "monster", "weapon", "item", "class", "terrain", "ritual", "terrain group", "spell", "magic path", "vfx", "affliction", "name list",
    "blessing pool", "corpse type", "terrain art", "sprite pack", "battle map", "battle scatter", "faction", "event", "plane", "player",
};

static int classByName(const char *name);
static const unsigned CONSOLE_CURRENTS[CONSOLE_KIND_RECORDS] = {
    RVA_MONSTER_CURRENT, RVA_WEAPON_CURRENT, RVA_ITEM_CURRENT, RVA_CLASS_CURRENT, RVA_TERRAIN_CURRENT, RVA_RITUAL_CURRENT, RVA_TERRAIN_GROUP_CURRENT,
};
static const char *const CONSOLE_BLOCK_SELECTS[CONSOLE_KINDS] = {
    [CONSOLE_KIND_SPELL] = "selectspell", [CONSOLE_KIND_PATH] = "selectspellpath", [CONSOLE_KIND_LOOK] = "selectvfx",
    [CONSOLE_KIND_AFFLICTION] = "selectaffliction", [CONSOLE_KIND_NAMES] = "selectnametype",
};
static int isConsoleBlockUsedAtEnd(int kind) { return kind >= CONSOLE_KIND_GROUND && kind <= CONSOLE_KIND_FACTION; }

enum { CONSOLE_COUNT_COSTS, CONSOLE_COUNT_START_ITEMS, CONSOLE_COUNT_START_TERRAINS, CONSOLE_COUNT_LIMITERS, CONSOLE_COUNTS };
static const struct { const char *word; unsigned int rva; int most; } CONSOLE_COUNTED[CONSOLE_COUNTS] = {
    [CONSOLE_COUNT_COSTS] = {"cost", RVA_PARSER_RITUAL_COSTS, 2 * RITUAL_COSTS_MAX},
    [CONSOLE_COUNT_START_ITEMS] = {"startitem", RVA_PARSER_STARTITEM_COUNT, PARSER_STARTITEM_MAX},
    [CONSOLE_COUNT_START_TERRAINS] = {"addstartterr", RVA_PARSER_STARTTERR_COUNT, CLASS_START_TERRAINS_MAX},
    [CONSOLE_COUNT_LIMITERS] = {"reclimiter", RVA_RECLIMITER_COUNT, RECRUIT_LIMITERS_MAX},
};

typedef struct {
    int kind, index;
    int outerKind, outerIndex;
    int mod, line;
    int first, last;
    int closed;
    int number;
    int nth;
    int written;
    char owner[MOD_NAME_MAX];
    int counts[CONSOLE_COUNTS];
    int offer;
    char name[CONSOLE_RECORD_NAME_BYTES];
} ConsoleSelection;
static ConsoleSelection consoleSelection = {.kind = -1, .outerKind = -1, .offer = -1};

static struct {
    struct { char *text; int number; } *lines;
    int count, capacity;
    ConsoleSelection before;
} consoleTyped;
static void dropConsoleEvent(void) {
    for (int i = 0; i < consoleTyped.count; i++) free(consoleTyped.lines[i].text);
    consoleTyped.count = 0;
}

typedef struct {
    const char *text;
    char word[48];
    const char *args;
    int texts, numbers;
    char *quoted[CONSOLE_LINE_TEXTS];
    int number[CONSOLE_LINE_NUMBERS];
    char *copy;
} ConsoleModLine;

static struct {
    int running;
    int modCommand;
    int standing;
    int goneSaid;
    int finishing;
    int number, mod;
    int first, last;
    int underMod;
    int failedAt;
    int blessChanges;
    int stopped;
    int refused;
    char error[1024];
} consoleCommand;

static int isConsoleLineRunning(void) { return consoleCommand.running; }
static void noteConsoleContentSet(void) { consoleCommand.standing++; }

enum { FORWARD_ABILITY, FORWARD_TEXT, FORWARD_LEVEL, FORWARD_STEP, FORWARD_GAINRIT };
typedef struct {
    int what, line, kind, index;
    const char *file;
    int ability, had, old;
    int at, limit;
    unsigned long long flags;
    char word[48], name[MONSTER_NAME_SIZE], was[RITUAL_STRING_SIZE];
} ConsoleForward;
static struct {
    int open, count, capacity;
    const char *file;
    ConsoleForward *checks;
} consolePaste;

static int isConsolePasteOpen(void) { return consolePaste.open; }

// ---- What a line met ---------------------------------------------------------------------------------
static int consoleTakesProblem(const char *text) {
    if (!consoleCommand.running) return 0;
    if (!consoleCommand.error[0]) snprintf(consoleCommand.error, sizeof consoleCommand.error, "%s", text);
    endAtWholeLetter(consoleCommand.error, sizeof consoleCommand.error);
    return 1;
}

static int consoleTakesScriptError(const char *mod, const char *error) {
    char text[sizeof consoleCommand.error];
    if (!consoleCommand.running || !consoleCommand.modCommand) return 0;
    snprintf(text, sizeof text, CONSOLE_COMMAND_TEXTS[CONSOLE_SAY_STOPPED], mod, error);
    return consoleTakesProblem(text);
}
static void noteConsoleCommandStopped(const char *mod) {
    char text[sizeof consoleCommand.error];
    snprintf(text, sizeof text, CONSOLE_COMMAND_TEXTS[CONSOLE_SAY_COMMAND_OFF], mod);
    if (consoleCommand.running) consoleTakesProblem(text);
}

static int isConsoleCommandRunning(void) { return consoleCommand.running; }

static int isConsoleLineRefusal(const char *mod, int line) {
    return !consoleCommand.finishing || line < 0 || (line >= consoleCommand.first && line <= consoleCommand.last && !strcmp(mod, spellModName(consoleCommand.mod)));
}

static struct {
    int noting;
    int count, capacity;
    unsigned int *hashes;
} consoleStanding;
static int isNotingConsoleRefusals(void) { return consoleStanding.noting; }

static int isConsoleRefusalStanding(const char *word, const char *mod, const char *reason, const char *details) {
    char text[1024];
    snprintf(text, sizeof text, "%s\n%s\n%s\n%s", word, mod, reason, details);
    unsigned int hash = gameWordHash(text);
    for (int i = 0; !consoleStanding.noting && i < consoleStanding.count; i++) {
        if (consoleStanding.hashes[i] != hash) continue;
        consoleStanding.hashes[i] = consoleStanding.hashes[--consoleStanding.count];
        return 1;
    }
    if (consoleStanding.noting && growList((void **)&consoleStanding.hashes, &consoleStanding.capacity, consoleStanding.count + 1, sizeof *consoleStanding.hashes))
        consoleStanding.hashes[consoleStanding.count++] = hash;
    return consoleStanding.noting;
}

static void noteConsoleC5mRefusal(const char *word, const char *mod, const char *reason, const char *details) {
    int line = -1;
    sscanf(details, "line=%d", &line);
    if (!consoleCommand.running || isConsoleRefusalStanding(word, mod, reason, details) || !isConsoleLineRefusal(mod, line)) return;
    if (!consoleCommand.error[0]) consoleCommand.refused = 1;
    char text[640];
    consoleRefusalText(word, reason, details, text, sizeof text);
    consoleTakesProblem(text);
}

static int consoleTakesLineProblem(const char *mod, int line, const char *text) {
    if (!consoleCommand.running) return 0;
    char at[16];
    snprintf(at, sizeof at, "%d", line);
    if (isConsoleRefusalStanding("", mod, at, text) || !isConsoleLineRefusal(mod, line)) return 1;
    if (consoleCommand.refused) consoleCommand.error[0] = 0, consoleCommand.refused = 0;
    return consoleTakesProblem(text);
}

// @platform-split mod_error_mode: an int on Windows, below 0 quiet and above 0 the box then the exit; a byte on Mac, 1 quiet and 0 both
#ifdef __APPLE__
#define MOD_ERROR_QUIET 1
static int modErrorMode(void) { return G8(RVA_MOD_ERROR_MODE); }
static void setModErrorMode(int mode) { G8(RVA_MOD_ERROR_MODE) = (unsigned char)mode; }
#else
#define MOD_ERROR_QUIET (-1)
static int modErrorMode(void) { return G32(RVA_MOD_ERROR_MODE); }
static void setModErrorMode(int mode) { G32(RVA_MOD_ERROR_MODE) = mode; }
#endif

static int consoleTakesModError(const char *text) {
    if (!consoleCommand.running) return 0;
    const char *blank = strstr(text, "\n\n");
    char what[1024];
    snprintf(what, sizeof what, "%s", blank ? blank + 2 : text);
    size_t n = strcspn(what, "\r\n");
    what[n] = 0;
    writeLogWarning("console_line_error", "reason=game_reported text=%s", what);
    consoleTakesProblem(what);
    setModErrorMode(MOD_ERROR_QUIET);
    return 1;
}

static void sayConsole(int ink, int say, ...) {
    char text[CONSOLE_ROW_BYTES + 1];
    va_list ap;
    va_start(ap, say);
    vsnprintf(text, sizeof text, CONSOLE_COMMAND_TEXTS[say], ap);
    va_end(ap);
    endAtWholeLetter(text, sizeof text);
    addConsoleRows(ink, text);
}

static int sayConsoleMixedNeeds(int say, const char *word, const char *monster) {
    if (!consoleCommand.running) return 0;
    sayConsole(CONSOLE_INK_NOTE, say, word, monster);
    return 1;
}
static int sayConsoleMixedNameless(const char *word, const char *monster) { return sayConsoleMixedNeeds(CONSOLE_SAY_NEEDS_RECNAME, word, monster); }
static int sayConsoleMixedEmpty(const char *word, const char *monster) { return sayConsoleMixedNeeds(CONSOLE_SAY_NEEDS_UNITS, word, monster); }

static int refuseConsoleLine(const char *reason, int say, ...) {
    char text[sizeof consoleCommand.error];
    va_list ap;
    va_start(ap, say);
    vsnprintf(text, sizeof text, CONSOLE_COMMAND_TEXTS[say], ap);
    va_end(ap);
    endAtWholeLetter(text, sizeof text);
    consoleCommand.error[0] = 0, consoleCommand.refused = 0;
    int running = consoleCommand.running;
    consoleCommand.running = 1;
    consoleTakesProblem(text);
    consoleCommand.running = running;
    writeLogWarning("console_line_refused", "reason=%s text=%s", reason, text);
    return 0;
}

// ---- Reading a line ------------------------------------------------------------------------------------
static size_t readConsoleLine(const char *from, size_t n, char *out, size_t size, int *marked) {
    size_t prefix = sizeof SIDECAR_LINE_PREFIX - 1;
    while (n && isspace((unsigned char)*from)) from++, n--;
    *marked = n >= prefix && !strncmp(from, SIDECAR_LINE_PREFIX, prefix);
    if (*marked) from += prefix, n -= prefix;
    const char *hash = memchr(from, '#', n);
    if (hash) n = (size_t)(hash - from);
    while (n && isspace((unsigned char)*from)) from++, n--;
    while (n && isspace((unsigned char)from[n - 1])) n--;
    if (n >= size) n = size - 1;
    memcpy(out, from, n);
    out[n] = 0;
    return n;
}

static int splitConsoleLine(const char *text, ConsoleModLine *line) {
    memset(line, 0, sizeof *line);
    line->text = text;
    size_t n = strcspn(text, " \t");
    snprintf(line->word, sizeof line->word, "%.*s", (int)(n < sizeof line->word ? n : sizeof line->word - 1), text);
    line->args = text + n;
    line->copy = strdup(line->args);
    if (!line->copy) return 0;
    for (char *c = line->copy; *c;) {
        if (*c == '"') {
            char *end = strchr(c + 1, '"');
            if (line->texts < CONSOLE_LINE_TEXTS) line->quoted[line->texts] = c + 1;
            line->texts++;
            if (!end) break;
            *end = 0;
            c = end + 1;
        } else if (isdigit((unsigned char)*c) || *c == '-') {
            char *end;
            long value = strtol(c, &end, 10);
            if (end == c) end = c + 1;
            if (line->numbers < CONSOLE_LINE_NUMBERS) line->number[line->numbers] = value > INT_MAX ? INT_MAX : value < INT_MIN ? INT_MIN : (int)value;
            line->numbers++;
            c = end;
        } else c++;
    }
    return 1;
}
static void freeConsoleLine(ConsoleModLine *line) { free(line->copy); }

static int consoleArgsAreCommand(const char *args, int words) {
    int first = 1;
    for (const char *c = args; *c;) {
        if (isspace((unsigned char)*c)) {
            c++;
            continue;
        }
        if (*c == '#') return 1;
        if (*c == '"') {
            const char *end = strchr(c + 1, '"');
            if (!end) return 1;
            c = end + 1;
        } else if (isdigit((unsigned char)*c) || (*c == '-' && isdigit((unsigned char)c[1]))) {
            c++;
            while (isdigit((unsigned char)*c)) c++;
            if (*c == ':' && c[1] == '"') c++;
        } else if (words && (isalpha((unsigned char)*c) || *c == '_')) {
            const char *word = c;
            while (isalnum((unsigned char)*c) || *c == '_') c++;
            size_t n = (size_t)(c - word);
            if (first && ((n == 3 && !strncmp(word, "and", 3)) || (n == 2 && !strncmp(word, "or", 2)))) return 0;
        } else return 0;
        first = 0;
    }
    return 1;
}

#define CONSOLE_LUA_COMMANDS "if or else elseif end next type"

static int consoleLuaWordIsCommand(const char *word, const char *args) {
    size_t n = strcspn(args, "#");
    while (n && isspace((unsigned char)args[n - 1])) n--;
    while (n && isspace((unsigned char)*args)) args++, n--;
    if (strcmp(word, "type")) return !n;
    size_t sign = n && *args == '-', digits = 0;
    while (sign + digits < n && isdigit((unsigned char)args[sign + digits])) digits++;
    return !n || (digits && sign + digits == n);
}

static int consoleStateHolds(lua_State *L, const char *word) {
    lua_pushglobaltable(L);
    lua_pushstring(L, word);
    int held = lua_rawget(L, -2) != LUA_TNIL;
    lua_pop(L, 2);
    return held;
}

static int isNearConsoleCommand(const char *word);
static int consoleWordMistyped(const char *word, const char *args) {
    static const char LUA_WORDS[] = "and break do else elseif end false for function goto if in local nil not or repeat return then true until while";
    if (!consoleLuaName(word, strlen(word)) || wordsHold(LUA_WORDS, word)) return 0;
    while (isspace((unsigned char)*args)) args++;
    if (!*args || *args == '#') return consoleSelection.kind >= 0 || isNearConsoleCommand(word);
    for (const char *c = args; *c && *c != '#';) {
        if (*c == '"') {
            const char *end = strchr(c + 1, '"');
            if (!end) return 1;
            c = end + 1;
        } else if (isalpha((unsigned char)*c) || *c == '_') return 0;
        else c++;
    }
    return consoleArgsAreCommand(args, 0);
}

static int consoleTextIsCommands(const char *text, lua_State *L) {
    if (consoleSelection.kind == CONSOLE_KIND_EVENT) return 1;
    while (*text) {
        size_t n = strcspn(text, "\n");
        const char *at = text;
        while (at < text + n && isspace((unsigned char)*at)) at++;
        size_t left = (size_t)(text + n - at);
        if (left >= sizeof SIDECAR_LINE_PREFIX - 1 && !strncmp(at, SIDECAR_LINE_PREFIX, sizeof SIDECAR_LINE_PREFIX - 1)) return 1;
        if (left && *at != '#') {
            char line[256], word[48];
            snprintf(line, sizeof line, "%.*s", (int)(left < sizeof line ? left : sizeof line - 1), at);
            size_t wordBytes = strcspn(line, " \t\r");
            if (wordBytes >= sizeof word) return 0;
            snprintf(word, sizeof word, "%.*s", (int)wordBytes, line);
            const char *args;
            int fits;
            int held = consoleStateHolds(L, word);
            if (consoleWordRule(word, -1, &args, &fits) == CONSOLE_WORD_NONE) return !held && consoleWordMistyped(word, line + wordBytes);
            if (wordsHold(CONSOLE_LUA_COMMANDS, word)) return consoleLuaWordIsCommand(word, line + wordBytes);
            return consoleArgsAreCommand(line + wordBytes, consoleTakesPlainWords(word)) && !held;
        }
        text += n + (text[n] == '\n');
    }
    return 0;
}

// ---- Names ---------------------------------------------------------------------------------------------
static const char *consoleRecordName(int kind, int i) {
    if (i < 0) return NULL;
    switch (kind) {
    case RECORD_MONSTER: {
        const unsigned char *record = monsterRecord(i);
        return record && *(const int *)(record + (RVA_MONSTER_SPRITES - RVA_MONSTER_TABLE)) != -1 ? (const char *)record : NULL;
    }
    case RECORD_WEAPON:
        if (i >= tableRecords(TABLE_WEAPON) || *(const int *)(contentRecord(CONTENT_WEAPON, i) + WEAPON_TRGRANK) == WEAPON_END_MARK) return NULL;
        break;
    case RECORD_ITEM:
        if (i > G32(RVA_ITEM_COUNT)) return NULL;
        break;
    case RECORD_CLASS:
        if (i > G32(RVA_CLASS_COUNT)) return NULL;
        break;
    case RECORD_TERRAIN:
        if (i > G32(RVA_LAST_TERRAIN)) return NULL;
        break;
    case RECORD_RITUAL:
        if (i > G32(RVA_RITUAL_COUNT)) return NULL;
        break;
    case CONSOLE_KIND_GROUP: return i < TERRAIN_GROUPS_MAX ? (const char *)GAME_PTR(RVA_TERRAIN_GROUP_NAMES) + (size_t)i * TERRAIN_GROUP_NAME_SIZE : NULL;
    case CONSOLE_KIND_SPELL: return spellSlot(i)->path == SPELL_END_PATH ? NULL : spellSlot(i)->name ? spellSlot(i)->name : "";
    case CONSOLE_KIND_PATH: return i >= spellPathTableSize() ? NULL : spellPathNames()[i] ? spellPathNames()[i] : "";
    case CONSOLE_KIND_LOOK: return i < customLooks.count ? customLooks.looks[i].name : NULL;
    case CONSOLE_KIND_AFFLICTION: return i >= customAfflictionCount ? NULL : customAfflictions[i].declared ? customAfflictions[i].name : "";
    case CONSOLE_KIND_NAMES: return i < nameLists.count ? nameLists.lists[i].list : NULL;
    case CONSOLE_KIND_POOL:
        if (!i) return BLESS_TATTOO_NAME;
        if (--i < BLESS_GAME_POOLS) return BLESS_GAME_POOL_NAMES[i];
        return !blessPools || i >= blessPoolCount ? NULL : blessPools[i].declared ? blessPools[i].name : "";
    case CONSOLE_KIND_CORPSE:
        if (i < customCorpseKindCount) return customCorpseKinds[i].declared ? customCorpseKinds[i].name : "";
        return i - customCorpseKindCount < corpseGroupCount ? corpseGroups[i - customCorpseKindCount].name : NULL;
    case CONSOLE_KIND_PACK: return i < spritePackCount ? spritePacks[i].name : NULL;
    case CONSOLE_KIND_FACTION: return i < factionCount ? factions[i].name : NULL;
    case CONSOLE_KIND_PLANE:
        if (i < PLANE_ELYSIUM2) return VANILLA_PLANE_SHORT_NAMES[i];
        return i - PLANE_ELYSIUM2 < customPlaneCount ? customPlanes[i - PLANE_ELYSIUM2].name : NULL;
    case CONSOLE_KIND_PLAYER:
        if (i < FACTION_PRESETS) return FACTION_PRESET_NAMES[i];
        return i - FACTION_PRESETS < factionCount ? factions[i - FACTION_PRESETS].name : NULL;
    default: return NULL;
    }
    return (const char *)contentRecord(kind, i);
}

static int consoleRecordExists(int kind, int i) {
    for (int k = 0; k <= i; k++)
        if (!consoleRecordName(kind, k)) return 0;
    return i >= 0;
}

static int findConsoleRecord(int kind, const char *name) {
    if (kind == RECORD_MONSTER) return monsterByName(name);
    if (kind == RECORD_CLASS) return classByName(name);
    if (kind == RECORD_RITUAL) return ritualByName(name, 0);
    if (kind == CONSOLE_KIND_PLANE && vanillaPlaneNamed(name) >= 0) return vanillaPlaneNamed(name);
    if (kind == CONSOLE_KIND_PLAYER) return playerNamed(name);
    const char *at;
    for (int i = 0; name[0] && (at = consoleRecordName(kind, i)); i++)
        if (!_stricmp(at, name)) return i;
    return -1;
}

static const char *consoleBareName(const char *name) {
    size_t digits = strspn(name, "0123456789");
    return (digits == 1 || digits == 2) && name[digits] == ':' ? name + digits + 1 : name;
}

static int bareConsoleName(const char *name, char out[CONSOLE_NAME_LETTERS + 1]) {
    int n = 0;
    for (const unsigned char *c = (const unsigned char *)name; *c && n < CONSOLE_NAME_LETTERS; c++)
        if (!strchr(" -'_", *c)) out[n++] = (char)tolower(*c);
    out[n] = 0;
    return n;
}

static int consoleNameDistance(const char *x, const char *y) {
    int n = (int)strlen(x), m = (int)strlen(y), row[CONSOLE_NAME_LETTERS + 1];
    for (int j = 0; j <= m; j++) row[j] = j;
    for (int i = 1; i <= n; i++) {
        int corner = row[0];
        row[0] = i;
        for (int j = 1; j <= m; j++) {
            int change = corner + (x[i - 1] != y[j - 1]), less = (row[j] < row[j - 1] ? row[j] : row[j - 1]) + 1;
            corner = row[j];
            row[j] = change < less ? change : less;
        }
    }
    return row[m];
}

typedef struct {
    const char *typed;
    size_t start;
    int count;
    struct { char name[CONSOLE_RECORD_NAME_BYTES]; int apart; } close[CONSOLE_CLOSE_NAMES];
} ConsoleCloseNames;
enum { CONSOLE_NAME_HOLDS = 100, CONSOLE_NAME_NEAR = 200 };
static void weighConsoleName(ConsoleCloseNames *closest, const char *name) {
    char typed[CONSOLE_NAME_LETTERS + 1], other[CONSOLE_NAME_LETTERS + 1];
    int letters = bareConsoleName(closest->typed, typed), length = bareConsoleName(name, other), place = 0;
    if (!letters || !length) return;
    int most = letters < 4 ? letters / 2 : letters < 6 ? 2 : letters / 3 + 1, apart = consoleNameDistance(other, typed);
    const char *held = letters > 2 ? strstr(other, typed) : NULL;
    if (held) apart += held == other ? 0 : CONSOLE_NAME_HOLDS;
    else {
        if (length > 2 && strstr(typed, other)) apart = 1;
        if (apart > most && (!closest->start || strncmp(other, typed, closest->start))) return;
        apart += CONSOLE_NAME_NEAR;
    }
    for (int k = 0; k < closest->count; k++)
        if (!_stricmp(closest->close[k].name, name)) return;
    while (place < closest->count && closest->close[place].apart <= apart) place++;
    if (place == CONSOLE_CLOSE_NAMES) return;
    if (closest->count < CONSOLE_CLOSE_NAMES) closest->count++;
    memmove(closest->close + place + 1, closest->close + place, (size_t)(closest->count - 1 - place) * sizeof closest->close[0]);
    snprintf(closest->close[place].name, sizeof closest->close[place].name, "%s", name);
    closest->close[place].apart = apart;
}
static void listConsoleCloseNames(const ConsoleCloseNames *closest) {
    if (!closest->count) return;
    ConsoleText list = {.n = 0};
    for (int k = 0; k < closest->count; k++) {
        if (k) appendConsoleString(&list, ", ");
        appendConsoleString(&list, closest->close[k].name);
    }
    sayConsole(CONSOLE_INK_NOTE, CONSOLE_SAY_CLOSEST, list.text);
}

static void listCloseConsoleNames(int kind, const char *name) {
    ConsoleCloseNames closest = {.typed = consoleBareName(name)};
    const char *at;
    for (int i = 0; closest.typed[0] && (at = consoleRecordName(kind, i)); i++) weighConsoleName(&closest, at);
    listConsoleCloseNames(&closest);
}
static void listCloseConsoleWords(const char *word);

static int countConsoleNames(int kind, const char *name) {
    int count = 0;
    if (kind == RECORD_MONSTER) {
        char nth[OFFSET_NAME_TEXT_MAX];
        do snprintf(nth, sizeof nth, "%d:%.100s", count, name);
        while (monsterByName(nth) >= 0 && ++count < FIND_MONSTER_MATCHES_MAX);
        return count;
    }
    const char *at;
    for (int i = 0; (at = consoleRecordName(kind, i)); i++) count += !_stricmp(at, name);
    return count;
}

// ---- The selection -------------------------------------------------------------------------------------
static void endConsoleBlock(int kind) {
    switch (kind) {
    case CONSOLE_KIND_SPELL:
        if (spellBlock.slot == SPELL_SLOT_NONE) healArmyDropPending();
        spellBlock.open = 0;
        break;
    case CONSOLE_KIND_LOOK: customLooks.open = customLooks.waits = 0; break;
    case CONSOLE_KIND_POOL: finishBlessBlock(); break;
    case CONSOLE_KIND_CORPSE: corpseBlock.open = 0; break;
    case CONSOLE_KIND_GROUND: looksBlock.open = 0; break;
    case CONSOLE_KIND_PACK: spritePackBlock.open = 0; break;
    case CONSOLE_KIND_BATTLEMAP: battleBlock.open = 0; break;
    case CONSOLE_KIND_SCATTER: scatterBlock.open = 0; break;
    case CONSOLE_KIND_FACTION:
        if (factionBlock.open) freeFactionLists(&factionBlock.draft);
        factionBlock.open = 0;
        break;
    case CONSOLE_KIND_EVENT: dropConsoleEvent(); break;
    default: break;
    }
}

static int isConsoleBlockOpen(void) {
    switch (consoleSelection.kind) {
    case CONSOLE_KIND_POOL: return blessBlock.open;
    case CONSOLE_KIND_CORPSE: return corpseBlock.open;
    case CONSOLE_KIND_GROUND: return looksBlock.open;
    case CONSOLE_KIND_PACK: return spritePackBlock.open;
    case CONSOLE_KIND_BATTLEMAP: return battleBlock.open;
    case CONSOLE_KIND_SCATTER: return scatterBlock.open;
    case CONSOLE_KIND_FACTION: return factionBlock.open;
    default: return 1;
    }
}

static int isConsoleMatchWaited(void) {
    return consoleSelection.kind == CONSOLE_KIND_LOOK ? customLooks.open && customLooks.waits : consoleSelection.kind == CONSOLE_KIND_PACK && spritePackBlock.waits;
}

static int isConsoleBlockRefused(void) {
    switch (consoleSelection.kind) {
    case CONSOLE_KIND_SPELL: return spellBlock.open && spellBlock.refused;
    case CONSOLE_KIND_LOOK: return customLooks.open && customLooks.refused;
    case CONSOLE_KIND_PACK: return spritePackBlock.open && spritePackBlock.refused;
    default: return 0;
    }
}

static void noteConsoleMatch(void) {
    consoleSelection.nth = 0, consoleSelection.owner[0] = 0;
    if (consoleSelection.kind == CONSOLE_KIND_SPELL)
        for (int i = 0; i < spellBlock.slot; i++) consoleSelection.nth += !_stricmp(consoleRecordName(CONSOLE_KIND_SPELL, i), consoleSelection.name);
    if (consoleSelection.kind == CONSOLE_KIND_LOOK && customLooks.open && !customLooks.refused && !customLooks.waits && !customLooks.row)
        snprintf(consoleSelection.owner, sizeof consoleSelection.owner, "%s", customLooks.looks[customLooks.look].modName);
}

static void dropConsoleSelection(void) {
    endConsoleBlock(consoleSelection.kind);
    consoleSelection.kind = consoleSelection.outerKind = consoleSelection.offer = -1;
    consoleSelection.closed = 0;
}

static int consoleRecordNumber(int kind, int index) { return kind == CONSOLE_KIND_GROUP ? -1000 - index : index; }

static const char *consoleSelectionName(void) {
    if (consoleSelection.kind >= 0 && netRoleNow() != NET_ROLE_SINGLE) dropConsoleSelection();
    if (consoleSelection.kind < 0) return "";
    if (consoleSelection.kind >= CONSOLE_KIND_RECORDS) {
        static char both[2 * CONSOLE_RECORD_NAME_BYTES + 2];
        const char *outer = consoleSelection.outerKind >= 0 ? consoleRecordName(consoleSelection.outerKind, consoleSelection.outerIndex) : NULL;
        if (!outer) return consoleSelection.name;
        snprintf(both, sizeof both, "%s %s", outer, consoleSelection.name);
        return both;
    }
    const char *name = consoleRecordName(consoleSelection.kind, consoleSelection.index);
    if (!name) return "";
    snprintf(consoleSelection.name, sizeof consoleSelection.name, "%s", name);
    if (!consoleSelection.name[0]) snprintf(consoleSelection.name, sizeof consoleSelection.name, "%s %d", CONSOLE_KIND_TEXTS[consoleSelection.kind], consoleRecordNumber(consoleSelection.kind, consoleSelection.index));
    return consoleSelection.name;
}

#define CONSOLE_TYPED_NAMES_MAX 64

// ---- What typed lines made ------------------------------------------------------------------------------
typedef struct {
    int kind, mod;
    int index;
    int said;
    int filler;
    char name[MAX_PATH];
} ConsoleMade;
static struct { ConsoleMade *things; int count, capacity; } consoleMade;

static int isConsoleTerrainGroupUsed(int group) {
    return group >= 0 && group < TERRAIN_GROUPS_MAX &&
           (consoleRecordName(CONSOLE_KIND_GROUP, group)[0] || memchr((const char *)GAME_PTR(RVA_TERRAIN_GROUP_MEMBERS) + (size_t)group * TERRAIN_TABLE_MAX, 1, TERRAIN_TABLE_MAX));
}

static int isConsoleThingThere(const ConsoleMade *m) {
    const char *mod = spellModName(m->mod);
    int there = 0;
    switch (m->kind) {
    case CONSOLE_KIND_GROUP: return isConsoleTerrainGroupUsed(m->index);
    case CONSOLE_KIND_SPELL: return m->index < VANILLA_SPELL_COUNT + spellTable.modSpells && !strcmp(spellSlot(m->index)->name, m->name);
    case CONSOLE_KIND_LOOK:
        for (int i = 0; i < customLooks.count; i++) there |= !_stricmp(customLooks.looks[i].name, m->name) && !strcmp(customLooks.looks[i].modName, mod);
        return there;
    case CONSOLE_KIND_PACK: return findSpritePack(mod, m->name) != NULL;
    case CONSOLE_KIND_GROUND:
        for (int i = 0; i < terrainLooksCount; i++) there |= terrainLooks[i].terrain == m->index && !strcmp(terrainLooks[i].mod, mod);
        return there;
    case CONSOLE_KIND_BATTLEMAP:
        for (int i = 0; i < battleMapCount; i++) there |= !strcmp(battleMaps[i].f.path, m->name) && !strcmp(battleMaps[i].mod, mod);
        return there;
    case CONSOLE_KIND_SCATTER:
        for (int i = 0; i < battleScatterCount; i++) there |= battleScatters[i].f.terrain == m->index && !strcmp(battleScatters[i].mod, mod);
        return there;
    default: break;
    }
    return m->kind >= CONSOLE_KIND_RECORDS ? findConsoleRecord(m->kind, m->name) >= 0 : !m->filler;
}

static const char *consoleMadeName(const ConsoleMade *m) {
    static char text[MAX_PATH + 32];
    const char *name = m->name;
    if (m->kind == CONSOLE_KIND_BATTLEMAP) {
        const char *folder = modFolder(m->mod);
        size_t n = strlen(folder);
        if (!strncmp(name, folder, n)) name += n + strspn(name + n, "/\\");
        snprintf(text, sizeof text, "%s %s", CONSOLE_KIND_TEXTS[m->kind], name);
        for (char *c = text; *c; c++)
            if (*c == '\\') *c = '/';
        return text;
    }
    int ofTerrain = m->kind == CONSOLE_KIND_GROUND || m->kind == CONSOLE_KIND_SCATTER;
    if (m->kind >= CONSOLE_KIND_RECORDS && !ofTerrain) return m->name;
    name = consoleRecordName(ofTerrain ? RECORD_TERRAIN : m->kind, m->index);
    if (name && name[0] && !ofTerrain) return name;
    if (name && name[0]) snprintf(text, sizeof text, "%s %s", CONSOLE_KIND_TEXTS[m->kind], name);
    else snprintf(text, sizeof text, "%s %d", CONSOLE_KIND_TEXTS[m->kind], consoleRecordNumber(m->kind, m->index));
    return text;
}

static void noteConsoleMade(const ConsoleMade *made) {
    for (int i = 0; i < consoleMade.count; i++) {
        const ConsoleMade *m = &consoleMade.things[i];
        if (m->kind == made->kind && m->index == made->index && m->mod == made->mod && !strcmp(m->name, made->name)) return;
    }
    if (!growList((void **)&consoleMade.things, &consoleMade.capacity, consoleMade.count + 1, sizeof *consoleMade.things)) {
        writeLogWarning("console_made_dropped", "reason=out_of_memory kind=%s name=%.200s", CONSOLE_KIND_TEXTS[made->kind], made->name);
        return;
    }
    consoleMade.things[consoleMade.count++] = *made;
}

static void noteConsoleTerrains(int last, int mod) {
    int selected = consoleSelection.kind == RECORD_TERRAIN ? consoleSelection.index : -1;
    for (int t = last + 1; t <= G32(RVA_LAST_TERRAIN); t++) {
        ContentUnder *under = keepContentUnder(RECORD_TERRAIN, t);
        if (under) under->made = 1;
        noteConsoleMade(&(ConsoleMade){.kind = RECORD_TERRAIN, .mod = mod, .index = t, .filler = 1});
    }
    for (int i = 0; selected >= 0 && i < consoleMade.count; i++)
        if (consoleMade.things[i].kind == RECORD_TERRAIN && consoleMade.things[i].index == selected) consoleMade.things[i].filler = 0;
}

static int consoleMakesKind(const char *word, int kind) {
    if (wordsHold("newcorpsetype newcorpsekind", word)) return CONSOLE_KIND_CORPSE;
    if (kind == CONSOLE_KIND_GROUP || kind == CONSOLE_KIND_GROUND || kind == CONSOLE_KIND_BATTLEMAP || kind == CONSOLE_KIND_SCATTER) return kind;
    return strncmp(word, "new", 3) ? -1 : kind;
}

static int isConsoleKindNamed(int kind) {
    return kind >= CONSOLE_KIND_RECORDS && kind != CONSOLE_KIND_GROUND && kind != CONSOLE_KIND_BATTLEMAP && kind != CONSOLE_KIND_SCATTER;
}

static ConsoleMade openConsoleMade(const ConsoleModLine *line, int kind, int mod) {
    ConsoleMade made = {.kind = kind, .mod = mod, .index = kind == CONSOLE_KIND_SPELL ? VANILLA_SPELL_COUNT + spellTable.modSpells : -1};
    if (isConsoleKindNamed(kind) && line->texts) snprintf(made.name, sizeof made.name, "%s", line->quoted[0]);
    if (isConsoleKindNamed(kind) && kind != CONSOLE_KIND_SPELL && isConsoleThingThere(&made)) made.kind = -1;
    return made;
}

static void closeConsoleMade(ConsoleMade *made, int ran) {
    int kind = made->kind;
    if (kind < 0 || (!ran && (!isConsoleKindNamed(kind) || !isConsoleThingThere(made)))) return;
    if (kind < CONSOLE_KIND_RECORDS) made->index = consoleSelection.index;
    else if (kind == CONSOLE_KIND_GROUND) made->index = looksBlock.f.terrain;
    else if (kind == CONSOLE_KIND_SCATTER) made->index = scatterBlock.f.terrain;
    else if (kind == CONSOLE_KIND_BATTLEMAP) snprintf(made->name, sizeof made->name, "%s", battleBlock.f.path);
    if ((kind == CONSOLE_KIND_GROUP || (kind >= CONSOLE_KIND_RECORDS && !isConsoleKindNamed(kind))) && isConsoleThingThere(made)) return;
    if (!ran) consoleCommand.standing++;
    noteConsoleMade(made);
}

typedef struct { ConsoleText text; int count, left; } ConsoleNames;
static void addConsoleName(ConsoleNames *names, const char *name) {
    if (names->left || names->count >= CONSOLE_TYPED_NAMES_MAX || names->text.n + strlen(name) > CONSOLE_ROW_BYTES - 100) {
        names->left++;
        return;
    }
    if (names->count++) appendConsoleString(&names->text, ", ");
    appendConsoleString(&names->text, name);
}
static void sayConsoleNames(ConsoleNames *names, int say) {
    if (names->left) appendConsoleCount(&names->text, names->left);
    if (names->count) sayConsole(CONSOLE_INK_NOTE, say, names->text.text);
}

static void sayConsoleMade(void) {
    ConsoleNames names = {.count = 0};
    for (int i = 0; i < consoleMade.count; i++) {
        ConsoleMade *m = &consoleMade.things[i];
        if (m->said || !isConsoleThingThere(m)) continue;
        m->said = 1;
        addConsoleName(&names, consoleMadeName(m));
    }
    sayConsoleNames(&names, CONSOLE_SAY_NOT_SAVED);
}

static int consoleLinesStand(void) { return consoleCommand.standing > 0; }

static void consoleSelectionBeforePass(int level) {
    if (level == 2) {
        int lost = consoleLinesStand() || consoleTyped.count;
        dropConsoleSelection();
        consoleCommand.goneSaid = consoleLinesStand();
        if (lost) {
            sayConsole(CONSOLE_INK_NOTE, CONSOLE_SAY_GONE);
            writeLog("console_commands_undone", "changes=%d", consoleCommand.standing);
        }
        consoleCommand.standing = consoleMade.count = 0;
    }
    consoleSelection.closed = 1;
}

// ---- Typed changes in a save ---------------------------------------------------------------------------
#define CONSOLE_TYPED_VERSION   1
static void addConsoleTypedChunk(SaveList *list) {
    if (saveTailPlayer >= 0 || netRoleNow() == NET_ROLE_OFFICIAL || !consoleLinesStand()) return;
    SaveBuffer chunk = {0};
    int count = 0, written = 0;
    for (int i = 0; i < consoleMade.count; i++) count += isConsoleThingThere(&consoleMade.things[i]);
    saveBufferInt(&chunk, CONSOLE_TYPED_VERSION);
    saveBufferInt(&chunk, consoleCommand.standing);
    saveBufferInt(&chunk, count);
    for (int i = 0; i < consoleMade.count && written < CONSOLE_TYPED_NAMES_MAX; i++)
        if (isConsoleThingThere(&consoleMade.things[i])) saveBufferString(&chunk, consoleMadeName(&consoleMade.things[i])), written++;
    writeLog("console_changes_written", "changes=%d made=%d", consoleCommand.standing, count);
    saveListAdd(list, SAVE_TAG_CTYP, &chunk);
}

static void useConsoleTypedChunk(const SaveChunk *chunk, SaveFile kind) {
    int said = consoleCommand.goneSaid;
    if (kind != SAVE_FILE_SAVE) return;
    consoleCommand.goneSaid = 0;
    if (!chunk) return;
    SaveCursor c = {chunk->payload, chunk->payload + chunk->size, 0};
    int version = saveCursorInt(&c), changes = saveCursorInt(&c), count = saveCursorInt(&c);
    ConsoleNames made = {.count = 0};
    char name[SAVE_STRING_MAX + 1];
    if (c.failed || version != CONSOLE_TYPED_VERSION || count < 0) {
        writeLogWarning("console_changes_dropped", "reason=%s", c.failed || version == CONSOLE_TYPED_VERSION ? "bad_chunk" : "other_version");
        return;
    }
    for (int i = 0; i < count && i < CONSOLE_TYPED_NAMES_MAX; i++) {
        saveCursorString(&c, name, sizeof name);
        if (c.failed) break;
        addConsoleName(&made, name);
    }
    if (!c.failed && count > CONSOLE_TYPED_NAMES_MAX) made.left += count - CONSOLE_TYPED_NAMES_MAX;
    if (!said) sayConsole(CONSOLE_INK_NOTE, CONSOLE_SAY_SAVE_GONE, changes);
    sayConsoleNames(&made, CONSOLE_SAY_SAVE_MADE_GONE);
    writeLog("console_changes_gone", "changes=%d made=%d names=%.200s", changes, count, made.text.text);
}

// ---- Values --------------------------------------------------------------------------------------------
typedef struct { char text[160]; } ConsoleValue;

static int pushConsoleValue(lua_State *L) {
    static const char *const TABLES[] = {"monster", "weapon", "item", "class", "terrain", "ritual"};
    int kind = (int)lua_tointeger(L, 1), index = (int)lua_tointeger(L, 2);
    const char *word = lua_tostring(L, 3);
    lua_pushcfunction(L, lGet);
    lua_pushstring(L, TABLES[kind]);
    lua_pushinteger(L, index);
    lua_pushstring(L, word);
    lua_call(L, 3, 1);
    return 1;
}
static ConsoleValue readConsoleValue(lua_State *L, int kind, int index, const char *word) {
    ConsoleValue value = {""};
    if (kind >= CONSOLE_KIND_RECORDS) return value;
    if (!strcmp(word, "name") || !strcmp(word, "setclassname") || !strcmp(word, "setname")) {
        const char *name = consoleRecordName(kind, index);
        if (name) snprintf(value.text, sizeof value.text, "\"%s\"", name);
        return value;
    }
    if (kind > RECORD_RITUAL || !lua_checkstack(L, 8)) return value;
    int top = lua_gettop(L);
    lua_pushcfunction(L, pushConsoleValue);
    lua_pushinteger(L, kind);
    lua_pushinteger(L, index);
    lua_pushstring(L, word);
    if (lua_pcall(L, 3, 1, 0) == LUA_OK) {
        if (lua_type(L, -1) == LUA_TBOOLEAN) snprintf(value.text, sizeof value.text, "%s", lua_toboolean(L, -1) ? "on" : "off");
        else if (lua_isinteger(L, -1)) {
            int number = (int)lua_tointeger(L, -1);
            const char *weapon = !strcmp(word, "itemwep") || !strcmp(word, "nextalwayswep") ? consoleRecordName(RECORD_WEAPON, number < 0 ? -number : number) : NULL;
            if (weapon && number) snprintf(value.text, sizeof value.text, "\"%s\"", weapon);
            else snprintf(value.text, sizeof value.text, "%lld", (long long)lua_tointeger(L, -1));
        } else if (lua_type(L, -1) == LUA_TSTRING) snprintf(value.text, sizeof value.text, "\"%s\"", lua_tostring(L, -1));
    }
    lua_settop(L, top);
    endAtWholeLetter(value.text, sizeof value.text);
    return value;
}

static int gainritPast(int ritual, const unsigned char *effect) {
    long long step = weaponLong(effect, RITUAL_FX_VALUE);
    return weaponInt(effect, 0) == RITUAL_FX_GAINRIT && ritual + step >= 0 && !isRitualStep(ritual, step);
}

static const char *consoleRecordBroken(const ContentState *before, int copied) {
    int kind = before->kind, size = before->record ? contentRecordSize(kind) : 0;
    const char *reason = NULL;
    unsigned char *record = size ? contentRecord(kind, before->index) : NULL, *after = record ? malloc((size_t)size) : NULL;
    if (!after) return NULL;
    memcpy(after, record, (size_t)size);
    memcpy(record, before->record, (size_t)size);
    if (kind == RECORD_RITUAL && !consolePaste.open && !isRitualLevelWrite(record, *(const int *)(after + RITUAL_LEVEL), *(const unsigned long long *)(after + RITUAL_FLAGS))) reason = "bad_level";
    for (int k = 0; kind == RECORD_MONSTER && k < MONSTER_ATTACK_MAX; k++) {
        const unsigned char *row = after + MONSTER_ATTACKS + k * MONSTER_ATTACK_SIZE;
        if (memcmp(row, record + MONSTER_ATTACKS + k * MONSTER_ATTACK_SIZE, MONSTER_ATTACK_SIZE) && weaponInt(row, 0) >= 1 &&
            !isAttackValue(weaponInt(row, 0), weaponInt(row, MONSTER_ATTACK_WEAPON), weaponLong(row, MONSTER_ATTACK_VALUE))) reason = "out_of_range";
    }
    ContentWriteRead entry = {.kind = kind, .index = before->index};
#define CONSOLE_CHECK(at, bytesWide) \
    do { \
        entry.offset = (int)(at), entry.width = (int)(bytesWide), entry.bytes = after + entry.offset; \
        int paired = kind == RECORD_RITUAL && (entry.offset == RITUAL_LEVEL || entry.offset == RITUAL_FLAGS); \
        if (!paired && entry.offset + entry.width <= size && memcmp(record + entry.offset, entry.bytes, (size_t)entry.width)) { \
            const char *why = contentWriteEntryRefusal(&entry); \
            if (why && strcmp(why, "no_place") && !reason) reason = why; \
        } \
    } while (0)
    AbilityPairs pairs = kind == RECORD_WEAPON ? (AbilityPairs){0} : abilityPairsOf(kind);
    for (int i = 0; i < pairs.count; i++) {
        const int *pair = (const int *)(after + pairs.offset + i * pairs.stride);
        lua_Integer min, max;
        if (!pair[0]) continue;
        if (consolePaste.open && kind == RECORD_MONSTER && monsterOffsetRange(pair[0], before->index, &min, &max) && pair[1] > max) continue;
        if (kind == RECORD_RITUAL && gainritPast(before->index, (const unsigned char *)pair)) {
            if (!consolePaste.open && !reason && memcmp(record + pairs.offset + i * pairs.stride, pair, (size_t)pairs.stride)) reason = "past_last_ritual";
            continue;
        }
        CONSOLE_CHECK(pairs.offset + i * pairs.stride, pairs.stride);
    }
    for (size_t i = 0; !copied && i < sizeof RECORD_WORDS / sizeof RECORD_WORDS[0]; i++)
        if (RECORD_WORDS[i].record == kind && RECORD_WORDS[i].kind != WORD_ABILITY) CONSOLE_CHECK(RECORD_WORDS[i].offset, RECORD_WORDS[i].size);
    for (int row = 0; !copied && row < (int)(sizeof CONTENT_VALUES / sizeof CONTENT_VALUES[0]); row++) {
        const GameVar *v = findGameVar(CONTENT_VALUES[row].name);
        if (!v || CONTENT_VALUES[row].kind != kind || (v->type != T_I16 && v->type != T_I32 && v->type != T_I64 && v->type != T_MONSTER_ATTACK)) continue;
        int count = v->count2 > 1 ? v->count2 : 1, width = v->type == T_I16 ? 2 : v->type == T_I32 ? 4 : 8;
        for (int i = 0; i < count; i++) CONSOLE_CHECK((int)(v->addr - contentTableRva(kind)) + (count > 1 ? i * v->stride2 : 0), width);
    }
#undef CONSOLE_CHECK
    memcpy(record, after, (size_t)size);
    free(after);
    return reason;
}

static int refuseBrokenConsoleLine(const char *reason, const char *word, int index) {
    if (!strcmp(reason, "bad_weapon_name")) {
        const char *prefix = weaponTypePrefix(weaponInt(contentRecord(RECORD_WEAPON, index), WEAPON_DMGTYPE));
        return refuseConsoleLine(reason, CONSOLE_SAY_WEAPON_NAME, word, prefix ? prefix : "");
    }
    if (!strcmp(reason, "past_last_ritual")) return refuseConsoleLine(reason, CONSOLE_SAY_NO_NEXT, word, CONSOLE_KIND_TEXTS[RECORD_RITUAL]);
    return refuseConsoleLine(reason, !strcmp(reason, "weapon_loop") ? CONSOLE_SAY_WEAPON_LOOP : !strcmp(reason, "bad_level") ? CONSOLE_SAY_LEVEL : CONSOLE_SAY_OUT_OF_RANGE, word);
}

static int consolePairValue(const unsigned char *record, int ability, int *had) {
    const int *pairs = (const int *)(record + MONSTER_ABILITIES);
    for (int i = 0; i < MONSTER_ABILITY_PAIRS && pairs[2 * i]; i++)
        if (pairs[2 * i] == ability) return *had = 1, pairs[2 * i + 1];
    return *had = 0;
}

static const char *unknownNameIn(const char *text, int limit, int *kind) {
    static char name[RITUAL_STRING_SIZE];
    *kind = RECORD_MONSTER;
    if (limit) return monsterByName(text + 1) >= 0 ? NULL : text + 1;
    if (*text == '|') return *kind = RECORD_ITEM, findConsoleRecord(RECORD_ITEM, text + 1) < 0 ? text + 1 : NULL;
    const char *bracket = *text == '(' ? strchr(text, ')') : NULL;
    for (const char *part = bracket ? bracket + 1 : text; part;) {
        const char *end = strstr(part, SUMMON_PART_SEPARATOR);
        snprintf(name, sizeof name, "%.*s", (int)(end ? (size_t)(end - part) : sizeof name - 1), part);
        const char *star = strchr(name, '*'), *monster = star ? star + 1 : name;
        if (monsterByName(monster) < 0) return monster;
        part = end ? end + sizeof SUMMON_PART_SEPARATOR - 1 : NULL;
    }
    return NULL;
}

static int consoleStepMissing(int monster, const char *word) {
    int ability = abilityIdOfWord(word), had, held = ability > 0 ? consolePairValue(contentRecord(RECORD_MONSTER, monster), ability, &had) : 0;
    int offset = ability == GROWTH_TIME_ABILITY ? MONSTER_ABILITY_GROWOFFS : ability >= STEP_SPAWN_FIRST && ability <= STEP_SPAWN_LAST ? MONSTER_ABILITY_SPAWNOFFS : 0;
    if (!offset || held <= 0 || (offset == MONSTER_ABILITY_GROWOFFS && growthChanceTotal(monster))) return 0;
    return monsterStepLands(monster, offset, consolePairValue(contentRecord(RECORD_MONSTER, monster), offset, &had)) ? 0 : ability;
}

static unsigned char *consoleTextList(const ConsoleForward *check, int *size, int *after) {
    int cls = check->kind == RECORD_CLASS, item = check->kind == RECORD_ITEM;
    *size = cls ? RECRUIT_LIMITER_SIZE : item ? ITEM_COMBATSPELL_MODE - ITEM_COMBATSUM_MONSTER : RITUAL_STRING_SIZE;
    *after = cls    ? RECRUIT_LIMITERS_MAX - 1 - (check->at % CLASS_RECRUIT_SIZE - RECRUIT_LIMITERS) / RECRUIT_LIMITER_SIZE
             : item ? 0 : RITUAL_STRINGS_MAX - 1 - (check->at - RITUAL_STRINGS) / RITUAL_STRING_SIZE;
    return contentRecord(cls ? CONTENT_CLASS_RECRUITS : check->kind, check->index);
}

static int addConsoleForward(ConsoleForward check, const char *word) {
    if (!growList((void **)&consolePaste.checks, &consolePaste.capacity, consolePaste.count + 1, sizeof consolePaste.checks[0])) return 0;
    snprintf(check.word, sizeof check.word, "%s", word);
    consolePaste.checks[consolePaste.count++] = check;
    return 1;
}

static int noteConsoleForward(const ContentState *before, const char *word, const char *args, const char *text, int number) {
    int kind = before->kind, index = before->index, namedKind;
    unsigned char *record = consolePaste.open && before->record ? contentRecord(kind, index) : NULL;
    ConsoleForward check = {.line = number, .file = consolePaste.file, .kind = kind, .index = index};
    for (int i = 0; record && kind == RECORD_MONSTER && i < MONSTER_ABILITY_PAIRS; i++) {
        const int *pair = (const int *)(record + MONSTER_ABILITIES) + 2 * i;
        lua_Integer min, max;
        if (!pair[0]) break;
        if (!monsterOffsetRange(pair[0], index, &min, &max) || pair[1] <= max) continue;
        check.old = consolePairValue(before->record, pair[0], &check.had);
        if (check.had && check.old == pair[1]) continue;
        check.what = FORWARD_ABILITY, check.ability = pair[0];
        if (!addConsoleForward(check, word)) return 0;
    }
    if (record && kind == RECORD_MONSTER && (check.ability = consoleStepMissing(index, word)) != 0) {
        check.what = FORWARD_STEP;
        return addConsoleForward(check, word);
    }
    if (record && kind == RECORD_RITUAL && !isRitualLevelWrite(before->record, *(const int *)(record + RITUAL_LEVEL), *(const unsigned long long *)(record + RITUAL_FLAGS))) {
        check.what = FORWARD_LEVEL, check.old = *(const int *)(before->record + RITUAL_LEVEL);
        check.flags = *(const unsigned long long *)(before->record + RITUAL_FLAGS) & (RITUAL_FLAG_FREE | RITUAL_FLAG_NOSTART);
        if (!addConsoleForward(check, word)) return 0;
    }
    for (int i = 0; record && kind == RECORD_RITUAL && i < RITUAL_FX_MAX; i++) {
        size_t at = RITUAL_FX + (size_t)i * RITUAL_FX_SIZE;
        if (!gainritPast(index, record + at) || !memcmp(record + at, before->record + at, RITUAL_FX_SIZE)) continue;
        check.what = FORWARD_GAINRIT, check.at = i;
        if (!addConsoleForward(check, word)) return 0;
    }
    if (!record || !text || !strpbrk(args, "qk") || !unknownNameIn(text, strchr(args, 'k') != NULL, &namedKind)) return 1;
    int size, after, bytes = kind == RECORD_CLASS ? CLASS_RECRUITS_SIZE : contentRecordSize(kind), d = 0;
    const unsigned char *was = kind == RECORD_CLASS ? before->recruits : before->record;
    if (kind == RECORD_CLASS) record = contentRecord(CONTENT_CLASS_RECRUITS, index);
    if (kind == RECORD_ITEM) d = ITEM_COMBATSUM_MONSTER;
    while (d < bytes && record[d] == was[d]) d++;
    if (d >= bytes) return 1;
    check.what = FORWARD_TEXT, check.limit = kind == RECORD_CLASS;
    snprintf(check.name, sizeof check.name, "%s", unknownNameIn(text, check.limit, &namedKind));
    int first = kind == RECORD_CLASS ? d - (d % CLASS_RECRUIT_SIZE - RECRUIT_LIMITERS) : kind == RECORD_ITEM ? ITEM_COMBATSUM_MONSTER : RITUAL_STRINGS;
    check.at = first;
    consoleTextList(&check, &size, &after);
    check.at += (d - first) / size * size;
    snprintf(check.was, sizeof check.was, "%.*s", size - 1, (const char *)was + check.at);
    return addConsoleForward(check, word);
}

static int consoleForwardMissing(const ConsoleForward *check) {
    const unsigned char *record = contentRecord(check->kind, check->index);
    int size, after, kind, had;
    if (check->what == FORWARD_STEP) return consoleStepMissing(check->index, check->word) != 0;
    if (check->what == FORWARD_LEVEL) return !isRitualLevel(*(const int *)(record + RITUAL_LEVEL), *(const unsigned long long *)(record + RITUAL_FLAGS));
    if (check->what == FORWARD_GAINRIT) return gainritPast(check->index, record + RITUAL_FX + (size_t)check->at * RITUAL_FX_SIZE);
    if (check->what == FORWARD_ABILITY) return !isMonsterAbilityValue(check->ability, check->index, consolePairValue(record, check->ability, &had));
    const char *text = (const char *)consoleTextList(check, &size, &after) + check->at;
    return *text && unknownNameIn(text, check->limit, &kind) != NULL;
}

static int consolePasteDraws(void) {
    for (int c = 0; c < consolePaste.count; c++)
        if (consolePaste.checks[c].what == FORWARD_ABILITY && consoleForwardMissing(&consolePaste.checks[c])) return 0;
    return 1;
}

static int takeBackConsoleForward(const ConsoleForward *check) {
    unsigned char *record = contentRecord(check->kind, check->index);
    if (!consoleForwardMissing(check)) return 0;
    if (check->what == FORWARD_STEP) return 1;
    if (check->what == FORWARD_LEVEL) {
        *(int *)(record + RITUAL_LEVEL) = check->old;
        *(unsigned long long *)(record + RITUAL_FLAGS) |= check->flags;
        return 1;
    }
    if (check->what == FORWARD_GAINRIT) {
        unsigned char *effects = record + RITUAL_FX;
        size_t at = (size_t)check->at * RITUAL_FX_SIZE, last = (RITUAL_FX_MAX - 1) * RITUAL_FX_SIZE;
        memmove(effects + at, effects + at + RITUAL_FX_SIZE, last - at);
        memset(effects + last, 0, RITUAL_FX_SIZE);
        return 1;
    }
    if (check->what == FORWARD_TEXT) {
        int size, after;
        char *text = (char *)consoleTextList(check, &size, &after) + check->at;
        if (check->was[0]) return snprintf(text, (size_t)size, "%s", check->was), 1;
        memmove(text, text + size, (size_t)after * (size_t)size);
        memset(text + (size_t)after * (size_t)size, 0, (size_t)size);
        if (check->limit && consoleSelection.kind == RECORD_CLASS && consoleSelection.index == check->index && consoleSelection.offer == check->at / CLASS_RECRUIT_SIZE &&
            consoleSelection.counts[CONSOLE_COUNT_LIMITERS] > 0) consoleSelection.counts[CONSOLE_COUNT_LIMITERS]--;
        return 1;
    }
    int *pairs = (int *)(record + MONSTER_ABILITIES), i = 0, n = 0;
    while (n < MONSTER_ABILITY_PAIRS && pairs[2 * n]) n++;
    while (i < n && pairs[2 * i] != check->ability) i++;
    if (check->had) return pairs[2 * i + 1] = check->old, 1;
    memmove(pairs + 2 * i, pairs + 2 * i + 2, (size_t)(n - i - 1) * 8);
    pairs[2 * n - 2] = pairs[2 * n - 1] = 0;
    return 1;
}

static void sayConsoleLineRefused(const char *file, int line) {
    if (file) sayConsole(CONSOLE_INK_ERROR, CONSOLE_SAY_FILE_LINE, file, line, consoleCommand.error);
    else if (line) sayConsole(CONSOLE_INK_ERROR, CONSOLE_SAY_LINE, line, consoleCommand.error);
    else addConsoleRows(CONSOLE_INK_ERROR, consoleCommand.error);
}

static int endConsolePaste(void) {
    int named = 0, last = 0;
    const char *file = NULL;
    consolePaste.open = 0;
    for (int c = consolePaste.count - 1; c >= 0; c--) consolePaste.checks[c].had = takeBackConsoleForward(&consolePaste.checks[c]);
    for (int c = 0; c < consolePaste.count; c++) {
        const ConsoleForward *check = &consolePaste.checks[c];
        if (!check->had || (check->line == last && check->file == file)) continue;
        last = check->line, file = check->file, named += check->what != FORWARD_STEP;
        if (check->what == FORWARD_STEP) refuseConsoleLine("no_next_monster", CONSOLE_SAY_NO_NEXT, check->word, CONSOLE_KIND_TEXTS[RECORD_MONSTER]);
        else if (check->what == FORWARD_TEXT) refuseConsoleLine("unknown_name", CONSOLE_SAY_NO_SUCH, CONSOLE_KIND_TEXTS[RECORD_MONSTER], check->name);
        else if (check->what == FORWARD_LEVEL) refuseConsoleLine("bad_level", CONSOLE_SAY_LEVEL, check->word);
        else if (check->what == FORWARD_GAINRIT) refuseConsoleLine("past_last_ritual", CONSOLE_SAY_NO_NEXT, check->word, CONSOLE_KIND_TEXTS[RECORD_RITUAL]);
        else refuseConsoleLine("past_last_monster", CONSOLE_SAY_OUT_OF_RANGE, check->word);
        sayConsoleLineRefused(check->file, check->line);
    }
    consolePaste.count = 0;
    consoleCommand.running = 1;
    refuseNamelessMixedOffers(), refuseEmptyMixedOffers();
    consoleCommand.running = 0;
    return named;
}

static void copyConsoleSideData(int kind, int from, int to, int mod) {
    int was = G32(CONSOLE_CURRENTS[kind]);
    G32(CONSOLE_CURRENTS[kind]) = to;
    if (kind == RECORD_MONSTER) carryCopiedMonsterWords(from, mod);
    else if (kind == RECORD_ITEM) carryCopiedItemWords(from, mod);
    else carryCopiedRitualWords(from, mod);
    G32(CONSOLE_CURRENTS[kind]) = was;
}

static int consoleSparePlace(int kind) {
    int count = kind == RECORD_MONSTER ? G32(RVA_MONSTER_COUNT) : kind == RECORD_ITEM ? G32(RVA_ITEM_COUNT) : G32(RVA_RITUAL_COUNT);
    int spare = (kind == RECORD_MONSTER ? tableRecords(TABLE_MONSTER) : kind == RECORD_ITEM ? tableRecords(TABLE_ITEM) : ritualSlotCount()) - 1;
    return spare - 1 > count ? spare : -1;
}

// ---- Finishing a line ----------------------------------------------------------------------------------
static void openConsoleNames(void) { reopenPlaneRefs(), reopenReformBanishRefs(); }
static void undoConsoleNames(void) {
    for (int i = 0; i < planeRefCount; i++) planeRefs[i].slot = -1;
    for (int i = 0; i < reformBanishRefCount; i++) reformBanishRefs[i].slot = -1;
}
static void finishConsoleNames(void) {
    findPlaneRefSlots();
    findReformBanishSlots();
    resolvePlaneNames(0);
    resolveFactionNames(2);
}

static void finishConsoleAiClass(void) {
    int cls = consoleSelection.index, *level = aiClassPair(cls, CLASS_ABILITY_AI_LEVEL_MIN);
    if (level && level[1] == AI_CLASS_NEITHER_LEVEL && aiClassValue(cls) != AI_CLASS_NEITHER) level[1] = 0;
    aiClassAfterPass(2);
}

static void finishConsoleItemGroups(void) {
    int last = G32(RVA_ITEM_COUNT);
    for (int i = 0; i <= last && i < tableRecords(TABLE_ITEM); i++) {
        unsigned long long mask;
        memcpy(&mask, contentRecord(CONTENT_ITEM, i) + ITEM_GROUP_MASK, sizeof mask);
        if (!(mask & (ITEM_GROUP_ONLY | ITEM_GROUP_NONE))) continue;
        markItemGroups();
        return;
    }
}

static void finishConsoleBlessings(void) {
    const BlessClassPool *open = blessClassChangeCount > consoleCommand.blessChanges ? findBlessClassPool(blessBlock.cls, blessBlock.pool) : NULL;
    const BlessClassChange *own = open && open->changeCount ? &open->changes[open->changeCount - 1] : NULL;
    for (int i = 0; i < blessClassPoolCount; i++)
        for (int k = 0; k < blessClassPools[i].changeCount; k++) {
            BlessClassChange *change = &blessClassPools[i].changes[k];
            if (change != own && change->fileLine == consoleCommand.number) change->fileLine = 0;
        }
    workOutBlessClassLists();
    findBlessPoolsMarked();
}

static void finishConsoleKills(void) {
    for (int i = 0; i < killRuleCount; i++) killRules[i].monster = monsterByName(killRules[i].name);
}

static void finishConsolePlaneShapes(void) {
    if (planeIndicesKnown()) resolvePlaneShapes();
}
static void finishConsoleTransports(void) {
    if (transportWordCount || transportEntryCount) transportsAfterPass(2);
}

static void finishConsoleScatter(void) {
    consoleCommand.first = 0, consoleCommand.last = INT_MAX;
    terrainScatterAfterPass(2);
}

static const struct { const char *words; void (*open)(void), (*undo)(void), (*finish)(void); void (*pass)(int); } CONSOLE_FINISHES[] = {
    {"planereq noplanereq setplane planeloc planeswap aionlyplane startplane homeplane reformplane banishplane setplayer failplayer promplayer "
     "wanderattack revertowner copystats copyritual clearspec clearritspec",
     openConsoleNames, undoConsoleNames, finishConsoleNames, NULL},
    {"aiclass", NULL, NULL, finishConsoleAiClass, NULL},
    {"itemgroup newitem copystats", NULL, NULL, finishConsoleItemGroups, NULL},
    {"translation", NULL, NULL, forgetLookedUpTexts, NULL},
    {"holy gainbless newblesspool selectglobalblesspool selectblesspool addbless removebless clearblesspool copyblesspool copystats clearspec "
     "copyritual clearritspec",
     NULL, NULL, finishConsoleBlessings, NULL},
    {"classhero clearclasshero nomercs", NULL, NULL, NULL, classWordsAfterPass},
    {"recxunits recxcom recname recvariant recnobase clearrec addunitrec addcomrec addmercrec", NULL, NULL, NULL, mixedRecruitsAfterPass},
    {"newcorpsetype newcorpsekind selectcorpsetype addcorpsetype clearcorpsetype corpsetype corpsekind raisecorpses needcorpses excludecorpses maxraise raiseinto "
     "farraisedead farraiseanimals farraisecorpses raisedead raiseanimals reanimate reanimateinto putcorpses copyritual clearritspec",
     NULL, NULL, NULL, settleCorpseWords},
    {"squareench enchherereq guildsquareench remsquareench incsquareench noenchherereq purgeguilds enchhide enchgold enchenemygold enchiron "
     "enchenemyiron enchtrade enchenemytrade enchlibrary enchsummon enchenemysummon enchitem enchgoldbonus enchironbonus enchtradebonus "
     "enchminebonus enchseabonus enchpirate enchadventurer enchbrigand enchmerc enchfort copyritual clearritspec",
     NULL, NULL, NULL, enchantWordsAfterPass},
    {"disenchantable disenchantname copyritual", NULL, NULL, NULL, disenchantWordsAfterPass},
    {"split copystats clearspec", NULL, NULL, NULL, splitWordsAfterPass},
    {"reanimate reanimateinto mutate", NULL, NULL, finishConsoleKills, NULL},
    {"randitemloc randnewitemloc", NULL, NULL, NULL, itemScryAfterPass},
    {"randomequip itemgrouponly", NULL, NULL, NULL, ritualWordsAfterPass},
    {"tripleentity tripleentityspellpath tripleentityterrain", NULL, NULL, NULL, tripleEntitiesAfterPass},
    {"wallcover wallrangebonus copystats clearspec selectfx copyritual clearritspec", NULL, NULL, NULL, wallWordsAfterPass},
    {"disableevent", NULL, NULL, NULL, disableEventsAfterPass},
    {"heartclaim wildspawn hotconvert fullforest", NULL, NULL, NULL, forestWordsAfterPass},
    {"transportmap transportheart transportterrain copystats clearspec", NULL, NULL, finishConsoleTransports, NULL},
    {"battlesize copystats clearspec", NULL, NULL, NULL, battleTokenSizesAfterPass},
    {"terrainscatter terraincenter terrainclearcenter", NULL, NULL, finishConsoleScatter, NULL},
    {"planeshape", NULL, NULL, finishConsolePlaneShapes, NULL},
    {"fallbackfont fontlanguage fontfile", NULL, NULL, NULL, fallbackFontsAfterPass},
};
#define CONSOLE_FINISH_COUNT ((int)(sizeof CONSOLE_FINISHES / sizeof CONSOLE_FINISHES[0]))
static void openConsoleLine(const char *word) {
    for (int i = 0; i < CONSOLE_FINISH_COUNT; i++)
        if (CONSOLE_FINISHES[i].open && wordsHold(CONSOLE_FINISHES[i].words, word)) CONSOLE_FINISHES[i].open();
}
static void undoConsoleLine(const char *word) {
    for (int i = 0; i < CONSOLE_FINISH_COUNT; i++)
        if (CONSOLE_FINISHES[i].undo && wordsHold(CONSOLE_FINISHES[i].words, word)) CONSOLE_FINISHES[i].undo();
}
static int finishConsoleLine(const char *word) {
    int running = consoleCommand.running;
    consoleCommand.running = consoleCommand.finishing = 1, consoleCommand.first = consoleCommand.last = consoleCommand.number;
    for (int i = 0; i < CONSOLE_FINISH_COUNT; i++) {
        if (!wordsHold(CONSOLE_FINISHES[i].words, word)) continue;
        if (CONSOLE_FINISHES[i].finish) CONSOLE_FINISHES[i].finish();
        else CONSOLE_FINISHES[i].pass(2);
    }
    consoleCommand.running = running, consoleCommand.finishing = 0;
    return !consoleCommand.error[0];
}

#define CONSOLE_KEPT_FAULTS "planeshape aiclass"
static void noteStandingConsoleLineRefusals(const char *word) {
    consoleStanding.count = 0;
    if (!wordsHold(CONSOLE_KEPT_FAULTS, word)) return;
    consoleStanding.noting = 1;
    finishConsoleLine(word);
    consoleStanding.noting = 0;
}

static void repaintConsoleGrounds(void) {
    for (int plane = 0; plane <= G32(RVA_LAST_PLANE) && plane < planeTableRecords(); plane++) markPlaneImageDirty(plane);
}

static void runConsoleBlockStep(int kind, int first, int last) {
    static void (*const STEPS[CONSOLE_KINDS])(int) = {
        [CONSOLE_KIND_GROUND] = terrainLooksAfterPass, [CONSOLE_KIND_PACK] = terrainScatterAfterPass, [CONSOLE_KIND_BATTLEMAP] = battleMapsAfterPass,
        [CONSOLE_KIND_SCATTER] = battleMapsAfterPass, [CONSOLE_KIND_FACTION] = factionWordsAfterPass,
    };
    if (!STEPS[kind]) return;
    consoleCommand.running = consoleCommand.finishing = 1, consoleCommand.first = first, consoleCommand.last = last;
    STEPS[kind](2);
    if (kind == CONSOLE_KIND_FACTION) resolveFactionNames(2), refuseFactionPlanesAfterScripts(2);
    if (kind == CONSOLE_KIND_GROUND) repaintConsoleGrounds();
    consoleCommand.running = consoleCommand.finishing = 0;
}

static void noteStandingConsoleRefusals(int kind) {
    int faction = factionBlock.open, battle = battleBlock.open, scatter = scatterBlock.open;
    consoleStanding.count = 0;
    if (kind != CONSOLE_KIND_FACTION && kind != CONSOLE_KIND_BATTLEMAP && kind != CONSOLE_KIND_SCATTER) return;
    factionBlock.open = battleBlock.open = scatterBlock.open = 0;
    consoleStanding.noting = 1;
    runConsoleBlockStep(kind, 0, 0);
    consoleStanding.noting = 0;
    factionBlock.open = faction, battleBlock.open = battle, scatterBlock.open = scatter;
}

static const struct { void **list; int *count; size_t size; } CONSOLE_STORES[] = {
    {(void **)&split.rules, &split.count, sizeof *split.rules},
    {(void **)&killRules, &killRuleCount, sizeof *killRules},
    {(void **)&transportWords, &transportWordCount, sizeof *transportWords},
    {(void **)&corpseRules, &corpseRuleCount, sizeof *corpseRules},
    {(void **)&forestWords, &forestWordCount, sizeof *forestWords},
    {(void **)&scatterLines, &scatterLineCount, sizeof *scatterLines},
    {(void **)&planeShapeDeclarations, &planeShapeDeclarationCount, sizeof *planeShapeDeclarations},
};
#define CONSOLE_STORE_COUNT ((int)(sizeof CONSOLE_STORES / sizeof CONSOLE_STORES[0]))
typedef struct {
    void *lists[CONSOLE_STORE_COUNT];
    int counts[CONSOLE_STORE_COUNT], blessChanges;
} ConsoleStores;
static ConsoleStores keepConsoleStores(void) {
    ConsoleStores kept = {.blessChanges = blessClassChangeCount};
    for (int i = 0; i < CONSOLE_STORE_COUNT; i++) {
        size_t bytes = (size_t)*CONSOLE_STORES[i].count * CONSOLE_STORES[i].size;
        kept.counts[i] = *CONSOLE_STORES[i].count;
        if (bytes && (kept.lists[i] = malloc(bytes))) memcpy(kept.lists[i], *CONSOLE_STORES[i].list, bytes);
    }
    return kept;
}
static void putConsoleStoresBack(const ConsoleStores *kept) {
    for (int i = 0; i < CONSOLE_STORE_COUNT; i++) {
        if (kept->counts[i] && !kept->lists[i]) continue;
        if (kept->counts[i]) memcpy(*CONSOLE_STORES[i].list, kept->lists[i], (size_t)kept->counts[i] * CONSOLE_STORES[i].size);
        *CONSOLE_STORES[i].count = kept->counts[i];
    }
    BlessClassPool *pool = blessClassChangeCount > kept->blessChanges ? findBlessClassPool(blessBlock.cls, blessBlock.pool) : NULL;
    if (pool) pool->changeCount -= blessClassChangeCount - kept->blessChanges, blessClassChangeCount = kept->blessChanges;
}
static void freeConsoleStores(ConsoleStores *kept) {
    for (int i = 0; i < CONSOLE_STORE_COUNT; i++) free(kept->lists[i]);
}

// ---- Running a line ------------------------------------------------------------------------------------
static int consoleArgKind(char letter) {
    static const struct { char letter; signed char kind; } KINDS[] = {
        {'m', RECORD_MONSTER}, {'w', RECORD_WEAPON}, {'i', RECORD_ITEM}, {'r', RECORD_RITUAL}, {'c', RECORD_CLASS}, {'p', CONSOLE_KIND_SPELL}, {'P', CONSOLE_KIND_PATH},
        {'l', CONSOLE_KIND_PLANE}, {'y', CONSOLE_KIND_PLAYER}, {'b', CONSOLE_KIND_POOL}, {'a', CONSOLE_KIND_FACTION},
    };
    for (size_t i = 0; i < sizeof KINDS / sizeof KINDS[0]; i++)
        if (KINDS[i].letter == letter || (letter != 'P' && KINDS[i].letter == tolower((unsigned char)letter))) return KINDS[i].kind;
    return -1;
}

static int isConsoleListFull(const char *word) {
    for (int i = 0; i < CONSOLE_COUNTS; i++)
        if (!strcmp(CONSOLE_COUNTED[i].word, word)) return consoleSelection.counts[i] >= CONSOLE_COUNTED[i].most;
    return 0;
}

static int checkConsoleNumber(const ConsoleModLine *line, char letter, int place, int number) {
    const ContentNumber *row = contentNumberRow(letter, line->word, place);
    long long min, max;
    if (!row && place == 1) row = contentNumberRow(letter, line->word, 0);
    if (contentNumberTakes(row, number, &min, &max)) return 1;
    writeLog("console_number_bounds", "word=%s place=%d value=%d min=%lld max=%lld row=%d", line->word, place, number, min, max, row != NULL);
    return refuseConsoleLine("out_of_range", CONSOLE_SAY_OUT_OF_RANGE, line->word);
}

static int consoleOfferStands(void) {
    if (consoleSelection.kind == RECORD_TERRAIN) return terrainRecruits.last >= 0 && terrainRecruits.lastTerrain == consoleSelection.index;
    return consoleSelection.offer >= 0;
}

static int isConsoleFontBad(const char *path) {
    FILE *f = fallbackCalls.openFont && fallbackCalls.closeFont ? fopen(path, "rb") : NULL;
    if (!f) return 0;
    fclose(f);
    void *font = fallbackCalls.openFont(path, 16);
    if (font) fallbackCalls.closeFont(font);
    return !font;
}

static int checkConsoleFile(const ConsoleModLine *line) {
    const char *name = line->texts ? line->quoted[0] : "";
    char path[MOD_PICTURE_PATH_SIZE], text[160];
    int width, height;
    int whole = snprintf(path, sizeof path, "%s/%s", modFolder(consoleCommand.mod), name);
    if (whole < 0 || whole >= (int)sizeof path) return refuseConsoleLine("name_too_long", CONSOLE_SAY_TOO_LONG);
    unsigned check = !strcmp(line->word, "sample") ? RVA_MOD_SAMPLE_CHECK : !strcmp(line->word, "fontfile") ? RVA_FONT_FILE_CHECK_FN : !strcmp(line->word, "mapfile") ? RVA_MAP_FILE_CHECK : 0;
    if (check) {
        int mode = modErrorMode();
        consoleCommand.running = 1, consoleCommand.error[0] = 0;
        GAME_FN(void (*)(const char *), check)(path);
        consoleCommand.running = 0;
        setModErrorMode(mode);
        if (consoleCommand.error[0]) return 0;
    }
    if ((!strcmp(line->word, "fontfile") || !strcmp(line->word, "fallbackfont")) && isConsoleFontBad(path)) return refuseConsoleLine("not_a_font", CONSOLE_SAY_NOT_A_FONT, line->word, name);
    if (!strcmp(line->word, "mapfile") && !planeFileMapsize(path, &width, &height)) return refuseConsoleLine("no_mapsize", CONSOLE_SAY_NOT_A_MAP, line->word, name);
    if (check) return 1;
    int kind = consoleSelection.kind;
    if ((kind != RECORD_MONSTER && kind != RECORD_ITEM && kind != RECORD_TERRAIN) || !consoleWordTakesKind(line->word, kind)) return 1;
    const char *reason = modPictures.fileExists ? modPictureProblem(path) : NULL;
    if (!reason) return 1;
    if (!scatterProblemText(reason, name, text, sizeof text)) snprintf(text, sizeof text, "%s", reason);
    return refuseConsoleLine(reason, CONSOLE_SAY_FILE, line->word, text);
}

static int checkConsoleArgs(const ConsoleModLine *line, const char *args, char letter) {
    int texts = 0, numbers = 0, place = 0, files = strchr(args, 'f') != NULL;
    for (int i = 0; i < line->texts && i < CONSOLE_LINE_TEXTS; i++) files |= strpbrk(args, "x@") && !strncmp(line->quoted[i], "./", 2);
    if (files && !consoleCommand.underMod) return refuseConsoleLine("no_mod_folder", CONSOLE_SAY_NEEDS_MOD, line->word);
    for (const char *a = args; *a; a++) {
        int optional = a[1] == '?', kind = consoleArgKind(*a), either = *a == 'x' || (kind >= 0 && isupper((unsigned char)*a));
        if (strchr("?!=@~", *a)) continue;
        if (*a == '^') {
            if (!consoleOfferStands()) return refuseConsoleLine("no_offer", CONSOLE_SAY_NO_OFFER, line->word);
            continue;
        }
        place++;
        const char *text = *a != '#' && texts < line->texts && texts < CONSOLE_LINE_TEXTS ? line->quoted[texts] : NULL;
        if (*a == '#' || (either && !text)) {
            if (numbers >= line->numbers && !optional) return refuseConsoleLine("no_number", CONSOLE_SAY_NEEDS_NUMBER, line->word);
            if (numbers >= line->numbers) continue;
            int number = numbers < CONSOLE_LINE_NUMBERS ? line->number[numbers] : 0;
            numbers++;
            if (*a == 'W' || *a == 'C') {
                if (number < (*a == 'C') || !consoleRecordExists(kind, number)) return refuseConsoleLine("out_of_range", CONSOLE_SAY_OUT_OF_RANGE, line->word);
            } else if (!checkConsoleNumber(line, letter, place, number)) return 0;
            continue;
        }
        if (!text || !text[0]) {
            if (optional) continue;
            return refuseConsoleLine("no_text", CONSOLE_SAY_NEEDS_NAME, line->word);
        }
        texts++;
        if (*a == 'k' && !strchr("$+-=", *text)) return refuseConsoleLine("no_sign", CONSOLE_SAY_NEEDS_SIGN, line->word);
        const char *unknown = *a == 'q' || *a == 'k' ? unknownNameIn(text, *a == 'k', &kind) : kind >= 0 && findConsoleRecord(kind, text) < 0 ? text : NULL;
        if (!unknown || (consolePaste.open && kind == RECORD_MONSTER && (*a == 'q' || (*a == 'k' && letter == 'C' && strchr("+-=", *text))))) continue;
        return refuseConsoleLine("unknown_name", CONSOLE_SAY_NO_SUCH, CONSOLE_KIND_TEXTS[kind], unknown);
    }
    return !strchr(args, 'f') || checkConsoleFile(line);
}

typedef struct { int spellLevel, spellMod, namesLevel, namesMod, ritualLevel, tableLevel, tableMod; } ConsoleReadState;
static ConsoleReadState enterConsoleRead(int mod) {
    ConsoleReadState was = {spellTable.lastLevel, spellTable.lastMod, nameLists.lastLevel, nameLists.lastMod, ritualsLeftOut.lastLevel, tableLineLastLevel, tableLineLastMod};
    spellTable.lastLevel = nameLists.lastLevel = ritualsLeftOut.lastLevel = tableLineLastLevel = 2;
    spellTable.lastMod = nameLists.lastMod = tableLineLastMod = mod;
    return was;
}
static void leaveConsoleRead(ConsoleReadState was) {
    if (refusedRitual.active) endRefusedRitual();
    endTableRefusals();
    spellTable.lastLevel = was.spellLevel, spellTable.lastMod = was.spellMod;
    nameLists.lastLevel = was.namesLevel, nameLists.lastMod = was.namesMod;
    ritualsLeftOut.lastLevel = was.ritualLevel, tableLineLastLevel = was.tableLevel, tableLineLastMod = was.tableMod;
}

static int runConsoleParser(const char *text, int mod, int number) {
    static char file[EVENT_FILE_SIZE];
    unsigned int fileId = sidecar.file;
    int currents[CONSOLE_KIND_RECORDS], mode = modErrorMode(), line = G32(RVA_MOD_LINE);
    char *fileNow = (char *)GAME_PTR(RVA_EVENT_FILE);
    memcpy(file, fileNow, sizeof file);
    snprintf(fileNow, sizeof file, "%s", CONSOLE_COMMAND_FILE);
    for (int k = 0; k < CONSOLE_KIND_RECORDS; k++) {
        currents[k] = G32(CONSOLE_CURRENTS[k]);
        G32(CONSOLE_CURRENTS[k]) = consoleSelection.kind == k ? consoleSelection.index : consoleSelection.outerKind == k ? consoleSelection.outerIndex : -1;
    }
    int counts[CONSOLE_COUNTS];
    for (int i = 0; i < CONSOLE_COUNTS; i++) counts[i] = G32(CONSOLE_COUNTED[i].rva), G32(CONSOLE_COUNTED[i].rva) = consoleSelection.counts[i];
    int offer = G32(RVA_CLASS_LAST_RECRUIT);
    G32(RVA_CLASS_LAST_RECRUIT) = consoleSelection.offer;
    G32(RVA_MOD_LINE) = number;
    sidecar.file = CONSOLE_FILE_ID;
    consoleCommand.running = 1, consoleCommand.number = number, consoleCommand.mod = mod, consoleCommand.blessChanges = blessClassChangeCount;
    consoleCommand.error[0] = 0, consoleCommand.refused = 0;
    ConsoleReadState read = enterConsoleRead(mod);
    modCommandHook(text, mod, 2);
    leaveConsoleRead(read);
    consoleCommand.running = 0;
    for (int i = 0; i < CONSOLE_COUNTS; i++) consoleSelection.counts[i] = G32(CONSOLE_COUNTED[i].rva), G32(CONSOLE_COUNTED[i].rva) = counts[i];
    consoleSelection.offer = G32(RVA_CLASS_LAST_RECRUIT), G32(RVA_CLASS_LAST_RECRUIT) = offer;
    setModErrorMode(mode);
    G32(RVA_MOD_LINE) = line;
    sidecar.file = fileId;
    memcpy(fileNow, file, sizeof file);
    for (int k = 0; k < CONSOLE_KIND_RECORDS; k++) {
        if (consoleSelection.kind == k || consoleSelection.kind < 0) {
            int now = G32(CONSOLE_CURRENTS[k]);
            if (now >= 0) consoleSelection.kind = k, consoleSelection.index = now;
            else if (consoleSelection.kind == k) consoleSelection.kind = -1;
        }
        G32(CONSOLE_CURRENTS[k]) = currents[k];
    }
    return !consoleCommand.error[0];
}

static int reopenConsoleBlock(int mod, int number) {
    int kind = consoleSelection.kind;
    if (kind < CONSOLE_KIND_RECORDS || !CONSOLE_BLOCK_SELECTS[kind] || !consoleSelection.closed) return 1;
    char line[CONSOLE_RECORD_NAME_BYTES + MOD_NAME_MAX + 32];
    if (consoleSelection.number) snprintf(line, sizeof line, "%s %d", CONSOLE_BLOCK_SELECTS[kind], consoleSelection.number);
    else if (consoleSelection.nth) snprintf(line, sizeof line, "%s \"%s\" %d", CONSOLE_BLOCK_SELECTS[kind], consoleSelection.name, consoleSelection.nth);
    else snprintf(line, sizeof line, "%s \"%s\"", CONSOLE_BLOCK_SELECTS[kind], consoleSelection.name);
    consoleSelection.kind = -1;
    if (!runConsoleParser(line, mod, number)) return 0;
    snprintf(line, sizeof line, MATCH_MOD_WORD " \"%s\"", consoleSelection.owner);
    if (consoleSelection.owner[0] && !runConsoleParser(line, mod, number)) return 0;
    if (kind == CONSOLE_KIND_SPELL) spellBlock.lines = consoleSelection.written;
    if (kind == CONSOLE_KIND_LOOK) customLooks.lines = consoleSelection.written, customLooks.matched = 0;
    consoleSelection.kind = kind, consoleSelection.closed = 0;
    return 1;
}

static void markConsoleBlockBefore(const ConsoleSelection *block, const char *path, int terrain, int from, int to) {
    const char *mod = spellModName(block->mod);
    for (int i = 0; block->kind == CONSOLE_KIND_BATTLEMAP && i < battleMapCount; i++)
        if (battleMaps[i].from == from && !strcmp(battleMaps[i].mod, mod) && !strcmp(battleMaps[i].f.path, path)) battleMaps[i].from = to;
    for (int i = 0; block->kind == CONSOLE_KIND_SCATTER && i < battleScatterCount; i++)
        if (battleScatters[i].from == from && !strcmp(battleScatters[i].mod, mod) && battleScatters[i].f.terrain == terrain) battleScatters[i].from = to;
}
_Static_assert(BATTLE_MAPS_FROM_WORDS == 1, "a declared one's mark");

static int keepConsoleFaction(const ConsoleSelection *block, Faction *before) {
    const Faction *f = block->kind == CONSOLE_KIND_FACTION ? findFaction(block->name) : NULL;
    if (!f) return 0;
    if (copyFactionToDraft(before, f)) return 1;
    freeFactionLists(before);
    return 0;
}

static void settleConsoleFaction(Faction *before, int refused, int planeNames) {
    Faction *f = refused ? findFaction(before->name) : NULL;
    if (!f) {
        freeFactionLists(before);
        return;
    }
    takeFactionDraft(f, before);
    fillFactionFromPreset(f);
    namedPlaneCount = planeNames;
}

static int closeConsoleBlock(void) {
    ConsoleSelection block = consoleSelection;
    int ran = 1, planeNames = namedPlaneCount;
    if (block.kind < CONSOLE_KIND_RECORDS) return 1;
    Faction before;
    int kept = keepConsoleFaction(&block, &before);
    noteStandingConsoleRefusals(block.kind);
    char path[sizeof battleBlock.f.path];
    int terrain = scatterBlock.f.terrain;
    snprintf(path, sizeof path, "%s", battleBlock.f.path);
    markConsoleBlockBefore(&block, path, terrain, 1, BATTLE_MAPS_EARLIER_PASS);
    if (isConsoleBlockOpen() && !(CONSOLE_BLOCK_SELECTS[block.kind] && block.closed)) ran = runConsoleParser("end", block.mod, block.line);
    markConsoleBlockBefore(&block, path, terrain, BATTLE_MAPS_EARLIER_PASS, 1);
    runConsoleBlockStep(block.kind, block.first, block.last);
    consoleStanding.count = 0;
    ran = ran && !consoleCommand.error[0];
    if (kept) settleConsoleFaction(&before, !ran, planeNames);
    dropConsoleSelection();
    if (block.outerKind >= 0) consoleSelection.kind = block.outerKind, consoleSelection.index = block.outerIndex;
    return ran;
}

static void leaveConsoleBlock(void) {
    consoleCommand.error[0] = 0;
    if (closeConsoleBlock()) return;
    addConsoleRows(CONSOLE_INK_ERROR, consoleCommand.error);
    consoleCommand.error[0] = 0;
}

static int consoleOuterKind(const char *word, int kind) {
    if (kind == CONSOLE_KIND_CORPSE && consoleSelection.kind <= RECORD_RITUAL) return consoleSelection.kind;
    return !strcmp(word, "selectblesspool") ? RECORD_CLASS : kind == CONSOLE_KIND_PACK ? RECORD_TERRAIN : -1;
}

static int runConsoleSelect(const ConsoleModLine *line, int kind, int mod, int number) {
    const char *name = line->texts ? line->quoted[0] : "";
    int makes = !strncmp(line->word, "new", 3), outer = consoleOuterKind(line->word, kind);
    int held = outer >= 0 && consoleSelection.kind == outer ? consoleSelection.index : -1;
    dropConsoleSelection();
    if (!strcmp(line->word, "selectblesspool") && held < 0) return refuseConsoleLine("no_class", CONSOLE_SAY_NEEDS_CLASS, line->word);
    if (held >= 0) consoleSelection.outerKind = outer, consoleSelection.outerIndex = held;
    if (!runConsoleParser(line->text, mod, number)) {
        endConsoleBlock(kind);
        dropConsoleSelection();
        return 0;
    }
    if (kind >= CONSOLE_KIND_RECORDS) {
        consoleSelection.kind = kind, consoleSelection.closed = 0, consoleSelection.mod = mod, consoleSelection.line = consoleSelection.first = consoleSelection.last = number;
        consoleSelection.number = line->texts ? 0 : line->number[0];
        int own = line->texts ? findConsoleRecord(kind, name) : -1;
        const char *spelt = own >= 0 ? consoleRecordName(kind, own) : NULL;
        if (line->texts) snprintf(consoleSelection.name, sizeof consoleSelection.name, "%s", spelt ? spelt : name);
        else snprintf(consoleSelection.name, sizeof consoleSelection.name, "%s %d", CONSOLE_KIND_TEXTS[kind], line->number[0]);
        consoleSelection.written = 0;
        noteConsoleMatch();
        if (!finishConsoleLine(line->word)) {
            dropConsoleSelection();
            return 0;
        }
        if (isConsoleBlockUsedAtEnd(kind)) sayConsole(CONSOLE_INK_NOTE, CONSOLE_SAY_AT_END, line->word);
        return 1;
    }
    if (consoleSelection.kind != kind || !consoleRecordExists(kind, consoleSelection.index)) {
        dropConsoleSelection();
        return makes ? refuseConsoleLine("no_room", CONSOLE_SAY_NO_ROOM, line->word) : refuseConsoleLine("out_of_range", CONSOLE_SAY_OUT_OF_RANGE, line->word);
    }
    if (makes) {
        ContentUnder *under = keepContentUnder(kind, consoleSelection.index);
        if (under) under->made = 1;
        finishConsoleLine(line->word);
    }
    writeLog("console_record_selected", "kind=%s index=%d name=%.60s", CONSOLE_KIND_TEXTS[kind], consoleSelection.index, consoleSelectionName());
    if (makes || !line->texts || line->numbers) return 1;
    int count = countConsoleNames(kind, name);
    if (count > 1 && kind == RECORD_MONSTER) sayConsole(CONSOLE_INK_NOTE, CONSOLE_SAY_TOOK_FIRST_MONSTER, count, name);
    else if (count > 1) sayConsole(CONSOLE_INK_NOTE, CONSOLE_SAY_TOOK_FIRST, count);
    return 1;
}

static int runConsoleEdit(const ConsoleModLine *line, int group, const char *args, lua_State *L, int mod, int number) {
    int kind = consoleSelection.kind, index = consoleSelection.index, copied = !strncmp(line->word, "copy", 4);
    if (strchr(args, '=') && isConsoleListFull(line->word)) return refuseConsoleLine("no_room", CONSOLE_SAY_NO_ROOM, line->word);
    if (number < consoleSelection.first) consoleSelection.first = number;
    if (number > consoleSelection.last) consoleSelection.last = number;
    ConsoleValue was = readConsoleValue(L, kind, index, line->word);
    ContentState before = keepContentState(kind, index);
    if (kind <= RECORD_RITUAL && (!before.record || !keepContentUnder(kind, index))) {
        freeContentState(&before);
        return refuseConsoleLine("out_of_memory", CONSOLE_SAY_NO_ROOM, line->word);
    }
    ConsoleSelection selected = consoleSelection;
    int source = copied && line->texts && kind <= RECORD_RITUAL ? findConsoleRecord(kind, line->quoted[0]) : -1, spare = -1;
    if (source >= 0) {
        memcpy(contentRecord(kind, index), contentRecord(kind, source), (size_t)contentRecordSize(kind));
        const char *broken = consoleRecordBroken(&before, 1);
        putContentState(&before);
        if (broken) {
            freeContentState(&before);
            return refuseBrokenConsoleLine(broken, line->word, index);
        }
        if ((spare = consoleSparePlace(kind)) >= 0) copyConsoleSideData(kind, index, spare, mod);
    }
    ConsoleStores stores = keepConsoleStores();
    noteStandingConsoleLineRefusals(line->word);
    openConsoleLine(line->word);
    ContentState opened = keepContentState(kind, index);
    int ran = runConsoleParser(line->text, mod, number);
    if (ran) ran = finishConsoleLine(line->word);
    consoleStanding.count = 0;
    int changed = contentStateChanged(&before);
    const char *broken = ran ? consoleRecordBroken(&before, copied) : NULL;
    if (broken) ran = refuseBrokenConsoleLine(broken, line->word, index);
    if (ran && !noteConsoleForward(&before, line->word, args, line->texts ? line->quoted[0] : NULL, number)) ran = refuseConsoleLine("out_of_memory", CONSOLE_SAY_NO_ROOM, line->word);
    ConsoleValue now = readConsoleValue(L, kind, index, line->word);
    const RecordWord *row = kind <= RECORD_RITUAL ? recordWordRow(kind, line->word) : NULL;
    int ability = row ? row->kind == WORD_ABILITY : abilityIdOfWord(line->word) >= 0, typed = line->numbers && !line->texts && line->number[0];
    if (ran && !changed && before.record && kind != RECORD_TERRAIN && (strchr(args, '!') || (ability && typed && !strcmp(now.text, "0"))))
        ran = refuseConsoleLine("no_room", CONSOLE_SAY_NO_ROOM, line->word);
    char error[sizeof consoleCommand.error];
    snprintf(error, sizeof error, "%s", consoleCommand.error);
    if (!ran) {
        openConsoleLine(line->word);
        putContentState(&opened);
        putConsoleStoresBack(&stores);
        if (spare >= 0) copyConsoleSideData(kind, spare, index, mod);
        undoConsoleLine(line->word);
        finishConsoleLine(line->word);
        snprintf(consoleCommand.error, sizeof consoleCommand.error, "%s", error);
    } else if (kind == RECORD_TERRAIN) noteTerrainRecordWritten(index);
    if (spare >= 0) copyConsoleSideData(kind, spare - 1, spare, mod);
    freeContentState(&before), freeContentState(&opened), freeConsoleStores(&stores);
    consoleSelection.kind = kind, consoleSelection.index = index;
    if (!ran) consoleSelection = selected;
    if (!ran && isConsoleBlockRefused()) dropConsoleSelection();
    if (!ran) return 0;
    if (wordsHold(MATCHSPELLPATH_WORD " " MATCH_MOD_WORD, line->word)) noteConsoleMatch();
    else consoleSelection.written = 1;
    if (was.text[0] && now.text[0] && strcmp(was.text, now.text)) sayConsole(CONSOLE_INK_OUTPUT, CONSOLE_SAY_CHANGED, line->word, was.text, now.text);
    else if (now.text[0] && !changed && !(line->texts && strchr(args, '~'))) sayConsole(CONSOLE_INK_OUTPUT, CONSOLE_SAY_UNCHANGED, line->word, now.text);
    if (kind == RECORD_MONSTER && !consolePaste.open && consoleStepMissing(index, line->word)) sayConsole(CONSOLE_INK_ERROR, CONSOLE_SAY_NO_NEXT, line->word, CONSOLE_KIND_TEXTS[RECORD_MONSTER]);
    if (group == CONSOLE_WORD_NEXT_TURN && G32(RVA_ACTIVE_PLAYER) >= 0) sayConsole(CONSOLE_INK_NOTE, CONSOLE_SAY_NEXT_TURN, line->word);
    return 1;
}

// ---- Events ----------------------------------------------------------------------------------------------
static int isConsoleEventAction(const char *text) {
    char word[24];
    snprintf(word, sizeof word, "%.*s", (int)strcspn(text, " \t"), text);
    return text[0] != '+' && text[0] != '-' && !wordsHold("playerevent squareevent endevent if or elseif else", word);
}

static struct { int variable, was; } consoleAddsTo = {-1, 0};

static int isConsoleEventLineBad(const char *text) {
    ConsoleModLine line;
    int ok = 1;
    if (!splitConsoleLine(text + (*text == '+' || *text == '-'), &line)) return !refuseConsoleLine("out_of_memory", CONSOLE_SAY_TOO_LONG);
    for (int i = 0; ok && i < line.numbers && i < CONSOLE_LINE_NUMBERS; i++)
        if (contentNumberRow(CONSOLE_KIND_LETTERS[CONSOLE_KIND_EVENT], line.word, i + 1)) ok = checkConsoleNumber(&line, CONSOLE_KIND_LETTERS[CONSOLE_KIND_EVENT], i + 1, line.number[i]);
    consoleAddsTo.variable = !strcmp(line.word, "addvar") && line.numbers && line.number[0] >= 0 ? line.number[0] < EVENT_VAR_COUNT ? line.number[0] : EVENT_VAR_COUNT - 1 : -1;
    if (consoleAddsTo.variable >= 0) consoleAddsTo.was = ((int *)GAME_PTR(RVA_EVENT_VARS))[consoleAddsTo.variable];
    freeConsoleLine(&line);
    return !ok;
}

static int consoleEventLineRefused(const char *line) {
    return consoleCommand.running && consoleSelection.kind == CONSOLE_KIND_EVENT && isConsoleEventLineBad(line);
}

static void consoleEventLineAfter(void) {
    if (!consoleCommand.running || consoleSelection.kind != CONSOLE_KIND_EVENT || consoleAddsTo.variable < 0) return;
    int *value = (int *)GAME_PTR(RVA_EVENT_VARS) + consoleAddsTo.variable;
    if (*value >= SHRT_MIN && *value <= SHRT_MAX) return;
    *value = consoleAddsTo.was;
    refuseConsoleLine("out_of_range", CONSOLE_SAY_OUT_OF_RANGE, "addvar");
}

static int consoleEventStopped(void) {
    if (!consoleCommand.running || consoleSelection.kind != CONSOLE_KIND_EVENT) return 0;
    if (!consoleCommand.stopped) {
        int frames = consoleBusyFrames;
        consoleCommand.running = 0;
        consoleCommand.stopped = watchConsoleBlock(modName(consoleCommand.mod), consolePasteDraws());
        consoleCommand.running = 1;
        if (frames != consoleBusyFrames && eventFinders.lineDepth) eventFindersLineEnd(), eventFindersLineBegin();
    }
    return consoleCommand.stopped != CONSOLE_STOP_NONE;
}

#define CONSOLE_WHOLE_WALK "chance"
#define CONSOLE_WALK_SQUARES 64

static void runEventLineParts(const char *line, int level) {
    static unsigned char marks[SQUARE_EVENT_A_SIZE];
    unsigned char *live = gameBase + RVA_SQUARE_EVENT_A;
    char word[48];
    const char *bare = line + (*line == '+' || *line == '-');
    int width = G32(RVA_MAP_DEPTH), height = G32(RVA_MAP_H), total = 0, left = 0, most = 2, rest;
    snprintf(word, sizeof word, "%.*s", (int)strcspn(bare, " \t"), bare);
    if (width > MAP_COLUMNS_MAX) width = MAP_COLUMNS_MAX;
    if (height > MAP_COLUMN_SQUARES) height = MAP_COLUMN_SQUARES;
    if (consoleCommand.running && consoleSelection.kind == CONSOLE_KIND_EVENT && G32(RVA_EVENT_STATE) == SQUARE_EVENT && !wordsHold(CONSOLE_WHOLE_WALK, word))
        for (int x = 0; x < width; x++)
            for (int y = 0; y < height; y++) total += live[x * MAP_COLUMN_SQUARES + y] != 0;
    if (!total) {
        nextEventLine(line, level);
        return;
    }
    rest = total;
    memcpy(marks, live, sizeof marks);
    for (int x = 0; x < width; x++) memset(live + x * MAP_COLUMN_SQUARES, 0, (size_t)height);
    for (int at = 0, end = width * MAP_COLUMN_SQUARES; G32(RVA_EVENT_STATE) == SQUARE_EVENT && !consoleCommand.error[0] && !consoleEventStopped();) {
        int first = at, taken = 0, marked = 0;
        for (; at < end && (taken < most || rest == 1); at++)
            if (at % MAP_COLUMN_SQUARES < height && marks[at]) live[at] = marks[at], taken++, rest--;
        if (!taken) break;
        unsigned long long began = consoleClock();
        nextEventLine(line, level);
        most = consoleClock() - began >= CONSOLE_BUSY_PUMP_MS ? 2 : CONSOLE_WALK_SQUARES;
        for (int i = first; i < at; i++) {
            if (i % MAP_COLUMN_SQUARES >= height) continue;
            marks[i] = live[i], live[i] = 0;
            marked += marks[i] != 0;
        }
        left += marked;
        if (!marked && G32(RVA_EVENT_STATE) == EVENT_FAILED) G32(RVA_EVENT_STATE) = SQUARE_EVENT;
    }
    memcpy(live, marks, sizeof marks);
    if (!left && !consoleCommand.stopped && !consoleCommand.error[0]) G32(RVA_EVENT_STATE) = EVENT_FAILED;
}

static void markConsoleGrounds(void) {
    int player = G32(RVA_TURN) < 0 ? -1 : G32(RVA_ACTIVE_PLAYER);
    GAME_FN(int (*)(int, int), RVA_MAP_BG_MARK)(-1, player);
    markCustomPlaneImages(player);
}

static int runConsoleEvent(int mod) {
    static char file[EVENT_FILE_SIZE];
    char *fileNow = (char *)GAME_PTR(RVA_EVENT_FILE);
    int line = G32(RVA_MOD_LINE), mode = modErrorMode(), ran = 0;
    memcpy(file, fileNow, sizeof file);
    snprintf(fileNow, sizeof file, "%s%s", consoleCommand.underMod ? modName(mod) : CONSOLE_COMMAND_FILE, consoleCommand.underMod ? MOD_FILE_SUFFIX : "");
    consoleCommand.running = 1, consoleCommand.mod = mod;
    consoleCommand.error[0] = 0, consoleCommand.refused = 0;
    for (int i = 0; i < consoleTyped.count && !consoleCommand.error[0] && !consoleEventStopped(); i++) {
        if (newunitsRunsBefore(consoleTyped.lines[i].text)) {
            consoleCommand.number = eventNewunits.line;
            runWaitingNewunits(3);
            setModErrorMode(mode);
            if (consoleCommand.error[0] || consoleEventStopped()) break;
        }
        G32(RVA_MOD_LINE) = consoleCommand.number = consoleTyped.lines[i].number;
        ran |= isConsoleEventAction(consoleTyped.lines[i].text) && G32(RVA_EVENT_STATE) >= PLAYER_EVENT;
        eventLineHook(consoleTyped.lines[i].text, 3);
        setModErrorMode(mode);
    }
    consoleCommand.running = 0;
    markConsoleGrounds();
    if (consoleCommand.error[0]) consoleCommand.failedAt = consoleCommand.number;
    G32(RVA_EVENT_STATE) = 0;
    G32(RVA_MOD_LINE) = line;
    memcpy(fileNow, file, sizeof file);
    if (consoleCommand.error[0] || consoleCommand.stopped) return 0;
    writeLog("console_event_run", "mod=%s lines=%d ran=%d", modName(mod), consoleTyped.count, ran);
    sayConsole(CONSOLE_INK_OUTPUT, ran ? CONSOLE_SAY_EVENT_RAN : CONSOLE_SAY_EVENT_HELD);
    return 1;
}

static int isConsoleEventLineShort(const ConsoleWords *event, const char *text) {
    ConsoleModLine line;
    if (strchr(event->args, '?') || !splitConsoleLine(text, &line)) return 0;
    int missing = line.numbers + line.texts < (int)strlen(event->args);
    freeConsoleLine(&line);
    return missing;
}

static int consoleFights;
static void consoleFightsBegin(const CallInfo *call) { (void)call, consoleFights++; }
static void consoleFightsEnd(const CallInfo *call) { (void)call, consoleFights -= consoleFights > 0; }
static int isConsoleInBattle(void) { return consoleFights > 0 || *(const unsigned char *)GAME_PTR(RVA_IN_BATTLE); }
static void consoleFightsInit(void) {
    int fights = apiObserve(SITE_DO_ALL_FIGHTS, consoleFightsBegin, consoleFightsEnd);
    writeInstallLog("console_fights_installed", fights, 1);
}

static int takeConsoleEventLine(const char *text, int mod, int number) {
    char word[48];
    const char *args, *bare = text + (*text == '+' || *text == '-');
    int fits;
    snprintf(word, sizeof word, "%.*s", (int)strcspn(bare, " \t"), bare);
    int opens = !consoleTyped.count, ends = !strcmp(word, "endevent");
    const ConsoleWords *event = NULL;
    for (int i = 0; i < CONSOLE_WORDS_COUNT; i++)
        if (CONSOLE_WORDS[i].group == CONSOLE_WORD_IN_EVENT && wordsHold(CONSOLE_WORDS[i].words, word)) event = &CONSOLE_WORDS[i];
    if (!opens && !event) {
        if (consoleWordRule(word, -1, &args, &fits) == CONSOLE_WORD_NONE) return refuseConsoleLine("unknown_word", CONSOLE_SAY_NO_WORD, word);
        return refuseConsoleLine("not_an_event_line", CONSOLE_SAY_WRONG_KIND, word, CONSOLE_KIND_TEXTS[CONSOLE_KIND_EVENT]);
    }
    if (event && isConsoleEventLineShort(event, bare)) return refuseConsoleLine("no_number", CONSOLE_SAY_NEEDS_NUMBER, word);
    if (ends && G32(RVA_ACTIVE_PLAYER) < 0) return refuseConsoleLine("no_game", CONSOLE_SAY_NEEDS_GAME, word);
    if (ends && isConsoleInBattle()) return refuseConsoleLine("in_battle", CONSOLE_SAY_IN_BATTLE, word);
    const char *after = bare + strlen(word);
    if (after[strspn(after, " \t")] != '"' && isConsoleEventLineBad(text)) return 0;
    char *copy = strdup(text);
    if (!copy || !growList((void **)&consoleTyped.lines, &consoleTyped.capacity, consoleTyped.count + 1, sizeof consoleTyped.lines[0])) {
        free(copy);
        return refuseConsoleLine("out_of_memory", CONSOLE_SAY_TOO_LONG);
    }
    consoleTyped.lines[consoleTyped.count].text = copy, consoleTyped.lines[consoleTyped.count++].number = number;
    if (!ends) return 1;
    int ran = runConsoleEvent(mod), closed = consoleSelection.closed;
    dropConsoleEvent();
    consoleSelection = consoleTyped.before;
    consoleSelection.closed |= closed;
    return ran;
}

static int openConsoleEvent(const ConsoleModLine *line, int mod, int number) {
    if (G32(RVA_ACTIVE_PLAYER) < 0) return refuseConsoleLine("no_game", CONSOLE_SAY_NEEDS_GAME, line->word);
    if (isConsoleInBattle()) return refuseConsoleLine("in_battle", CONSOLE_SAY_IN_BATTLE, line->word);
    dropConsoleEvent();
    consoleTyped.before = consoleSelection;
    consoleSelection = (ConsoleSelection){.kind = CONSOLE_KIND_EVENT, .outerKind = -1, .mod = mod, .line = number};
    snprintf(consoleSelection.name, sizeof consoleSelection.name, "%s", line->word);
    return takeConsoleEventLine(line->text, mod, number);
}

// ---- One line, whatever it is ----------------------------------------------------------------------------
static int consoleRowKind(const ConsoleWords *row) { return (int)(strchr(CONSOLE_KIND_LETTERS, row->kinds[0]) - CONSOLE_KIND_LETTERS); }

static int runConsoleModLine(const char *text, lua_State *L, int mod, int number) {
    ConsoleModLine line;
    const char *args;
    int fits, outerFits = 0, ran = 0, counts = 0, lastTerrain = G32(RVA_LAST_TERRAIN);
    if (consoleSelection.kind == CONSOLE_KIND_EVENT) return takeConsoleEventLine(text, mod, number);
    if (!isConsoleBlockOpen()) leaveConsoleBlock();
    if (!splitConsoleLine(text, &line)) return refuseConsoleLine("out_of_memory", CONSOLE_SAY_TOO_LONG);
    int group = consoleWordRule(line.word, consoleSelection.kind, &args, &fits), inGame = G32(RVA_ACTIVE_PLAYER) >= 0;
    if (!fits && consoleSelection.outerKind >= 0) consoleWordRule(line.word, consoleSelection.outerKind, &args, &outerFits);
    int noRecords = (group == CONSOLE_WORD_ANYWHERE || group == CONSOLE_WORD_NEXT_GAME || group == CONSOLE_WORD_FILE || group == CONSOLE_WORD_MOD) && !consoleWordTakesKind(line.word, consoleSelection.kind);
    if (consoleSelection.kind >= CONSOLE_KIND_RECORDS && (outerFits || (fits && noRecords))) {
        if (!CONSOLE_BLOCK_SELECTS[consoleSelection.kind] || isConsoleMatchWaited()) leaveConsoleBlock();
        else consoleSelection.closed = 1;
        group = consoleWordRule(line.word, consoleSelection.kind, &args, &fits);
    }
    int kind = consoleSelection.kind;
    const ConsoleWords *select = group == CONSOLE_WORD_SELECT ? consoleWordsRow(line.word, -1) : NULL;
    if (select) leaveConsoleBlock();
    ConsoleMade made = openConsoleMade(&line, consoleMakesKind(line.word, select ? consoleRowKind(select) : -1), mod);
    switch (group) {
    case CONSOLE_WORD_NONE: refuseConsoleLine("unknown_word", CONSOLE_SAY_NO_WORD, line.word); break;
    case CONSOLE_WORD_IN_EVENT: refuseConsoleLine("only_in_event", CONSOLE_SAY_IN_EVENT, line.word); break;
    case CONSOLE_WORD_INFO: refuseConsoleLine("only_in_file", CONSOLE_SAY_FILE_ONLY, line.word); break;
    case CONSOLE_WORD_SETTING: refuseConsoleLine("only_in_settings", CONSOLE_SAY_SETTING, line.word); break;
    case CONSOLE_WORD_NEW_SLOT: refuseConsoleLine("save_would_not_load", CONSOLE_SAY_NEW_SLOT, line.word); break;
    case CONSOLE_WORD_LANGUAGE: refuseConsoleLine("only_in_file", CONSOLE_SAY_LANGUAGE, line.word); break;
    case CONSOLE_WORD_DATA_CAP: refuseConsoleLine("only_in_file", CONSOLE_SAY_DATA_CAP, line.word); break;
    case CONSOLE_WORD_NO_EFFECT: refuseConsoleLine("no_effect", CONSOLE_SAY_NO_EFFECT, line.word); break;
    case CONSOLE_WORD_EVENT: ran = openConsoleEvent(&line, mod, number); break;
    case CONSOLE_WORD_END:
        ran = closeConsoleBlock();
        if (kind < CONSOLE_KIND_RECORDS) sayConsole(CONSOLE_INK_NOTE, CONSOLE_SAY_NO_BLOCK);
        break;
    case CONSOLE_WORD_SELECT: {
        int selects = consoleRowKind(select);
        ran = checkConsoleArgs(&line, select->args, select->kinds[0]) && runConsoleSelect(&line, selects, mod, number);
        if (!ran) dropConsoleSelection();
        counts = !strncmp(line.word, "new", 3) || selects == CONSOLE_KIND_CORPSE || G32(RVA_LAST_TERRAIN) != lastTerrain;
        break;
    }
    default:
        counts = 1;
        if (!fits) {
            if (kind < 0) refuseConsoleLine("nothing_selected", CONSOLE_SAY_NOTHING_SELECTED, line.word);
            else refuseConsoleLine("wrong_kind", CONSOLE_SAY_WRONG_KIND, line.word, CONSOLE_KIND_TEXTS[kind]);
        } else if (!checkConsoleArgs(&line, args, consoleNumberLetter(line.word, kind)) || !reopenConsoleBlock(mod, number)) break;
        else if (kind >= 0 && consoleWordTakesKind(line.word, kind)) ran = runConsoleEdit(&line, group, args, L, mod, number);
        else {
            consoleCommand.modCommand = group == CONSOLE_WORD_MOD;
            ran = runConsoleParser(line.text, mod, number) && finishConsoleLine(line.word);
            consoleCommand.modCommand = 0;
        }
        if (ran && group == CONSOLE_WORD_NEXT_GAME && inGame) sayConsole(CONSOLE_INK_NOTE, CONSOLE_SAY_NEXT_GAME, line.word);
    }
    if (ran && counts) consoleCommand.standing++;
    if (select) noteConsoleTerrains(lastTerrain, mod);
    closeConsoleMade(&made, ran);
    freeConsoleLine(&line);
    return ran;
}

static void suggestConsoleNames(const char *text) {
    ConsoleModLine line;
    const char *args;
    int fits, texts = 0;
    if (!splitConsoleLine(text + (consoleSelection.kind == CONSOLE_KIND_EVENT && (*text == '+' || *text == '-')), &line)) return;
    int group = consoleWordRule(line.word, consoleSelection.kind, &args, &fits);
    if (group == CONSOLE_WORD_NONE) listCloseConsoleWords(line.word);
    const ConsoleWords *row = group == CONSOLE_WORD_SELECT ? consoleWordsRow(line.word, -1) : NULL;
    if (row) {
        int kind = consoleRowKind(row);
        if (line.texts && strncmp(line.word, "new", 3) && findConsoleRecord(kind, line.quoted[0]) < 0) listCloseConsoleNames(kind, line.quoted[0]);
    } else {
        for (const char *a = args; *a && texts < line.texts && texts < CONSOLE_LINE_TEXTS; a++) {
            int kind = consoleArgKind(*a);
            if (kind >= 0 && findConsoleRecord(kind, line.quoted[texts]) < 0) {
                listCloseConsoleNames(kind, line.quoted[texts]);
                break;
            }
            texts += kind >= 0 || *a == 's' || *a == 'x' || *a == 'f';
        }
    }
    freeConsoleLine(&line);
}

typedef struct {
    LuaScript *script;
    int mod;
    int lines;
    int ran, failed, left, stopped;
} ConsoleRun;
static void runConsoleLines(ConsoleRun *run, const char *text);

static void stopConsoleRun(ConsoleRun *run, int why) {
    run->stopped = why;
    addConsoleRows(CONSOLE_INK_ERROR, consoleStopText(why));
    writeLogWarning("console_line_stopped", "state=%s reason=%s", run->script->mod, consoleStopReason(why));
}

static int runConsoleInclude(ConsoleRun *run, const char *text) {
    char file[INCLUDE_FILE_MAX + 2] = "-", path[MAX_PATH], why[300];
    if (consolePaste.file) return refuseConsoleLine("include_not_here", CONSOLE_SAY_INCLUDED, INCLUDE_WORD);
    if (!consoleCommand.underMod) return refuseConsoleLine("no_mod_folder", CONSOLE_SAY_NEEDS_MOD, INCLUDE_WORD);
    const char *reason = readIncludeLine(text, file, sizeof file) < 0 ? "bad_include_line" : findIncludedFile(run->mod, file, path, sizeof path);
    char *lines = reason ? NULL : readSettingsFileText(modName(run->mod), path, 0);
    if (!reason && !lines) reason = "file_not_found";
    if (reason) {
        includeProblemText(reason, file, why, sizeof why);
        return refuseConsoleLine(reason, CONSOLE_SAY_FILE, INCLUDE_WORD, why);
    }
    consolePaste.open = 1;
    leaveConsoleBlock();
    dropConsoleSelection();
    consolePaste.file = includeLabelText(includeLabelIndex(includeFileName(file))) + 1;
    writeLog("console_file_run", "mod=%s file=%s", modName(run->mod), consolePaste.file);
    runConsoleLines(run, lines);
    free(lines);
    int open = consoleSelection.kind == CONSOLE_KIND_EVENT;
    if (!open) leaveConsoleBlock();
    dropConsoleSelection();
    consolePaste.file = NULL;
    if (run->failed || run->stopped) return -1;
    return open ? refuseConsoleLine("no_endevent", CONSOLE_SAY_NO_ENDEVENT) : 1;
}

static void runConsoleLines(ConsoleRun *run, const char *text) {
    size_t size = strlen(text) + 1;
    char *line = malloc(size);
    int number = 0;
    if (!line) {
        addConsoleRows(CONSOLE_INK_ERROR, "not enough memory");
        return;
    }
    for (const char *at = text; *at;) {
        size_t n = strcspn(at, "\n");
        int marked;
        number++;
        size_t length = readConsoleLine(at, n, line, size, &marked);
        at += n + (at[n] == '\n');
        if (!length || (marked && consolePaste.file && !includeFileIsC5m(consolePaste.file))) continue;
        int why = run->ran && !run->failed && !run->stopped ? watchConsoleBlock(run->script->mod, consolePasteDraws()) : CONSOLE_STOP_NONE;
        if (why) stopConsoleRun(run, why);
        if (run->failed || run->stopped) {
            run->left++;
            continue;
        }
        int include = consoleSelection.kind != CONSOLE_KIND_EVENT && readIncludeLine(line, (char[INCLUDE_FILE_MAX + 2]){0}, INCLUDE_FILE_MAX + 2);
        consoleCommand.stopped = CONSOLE_STOP_NONE;
        int ran = length >= CONSOLE_COMMAND_LINE_MAX ? refuseConsoleLine("too_long", CONSOLE_SAY_TOO_LONG)
                : include                            ? runConsoleInclude(run, line)
                                                     : runConsoleModLine(line, run->script->L, run->mod, number);
        run->ran += ran > 0;
        if (ran) continue;
        if (consoleCommand.stopped) {
            stopConsoleRun(run, consoleCommand.stopped);
            continue;
        }
        run->failed = consoleCommand.failedAt ? consoleCommand.failedAt : number;
        sayConsoleLineRefused(consolePaste.file, run->lines || consolePaste.file ? run->failed : 0);
        suggestConsoleNames(line);
    }
    free(line);
}

static int runConsoleCommands(const char *text, LuaScript *target) {
    LuaScript *s = target ? target : consoleScript();
    if (!s || !s->L || !lua_checkstack(s->L, 4) || !consoleTextIsCommands(text, s->L)) return 0;
    consoleCommand.underMod = target != NULL, consoleCommand.failedAt = 0;
    int mod = modIndexByName(target ? target->mod : COE5SE_MOD);
    const char *problem = netRoleNow() != NET_ROLE_SINGLE ? "network_game" : mod < 0 ? "no_mod" : G32(RVA_MOD_LINE) != -1 || G32(RVA_EVENT_STATE) != 0 ? "mods_read" : NULL;
    if (problem) {
        refuseConsoleLine(problem, mod < 0 ? CONSOLE_SAY_NO_MOD : netRoleNow() != NET_ROLE_SINGLE ? CONSOLE_SAY_NETWORK : CONSOLE_SAY_BUSY,
                          target ? target->mod : COE5SE_MOD);
        addConsoleRows(CONSOLE_INK_ERROR, consoleCommand.error);
        dropConsoleSelection();
        return 1;
    }
    if (consoleSelection.kind >= CONSOLE_KIND_RECORDS && consoleSelection.mod != mod) {
        if (CONSOLE_BLOCK_SELECTS[consoleSelection.kind]) consoleSelection.closed = 1;
        else if (consoleSelection.kind != CONSOLE_KIND_EVENT) leaveConsoleBlock();
        consoleSelection.mod = mod;
    }
    ConsoleRun run = {.script = s, .mod = mod, .stopped = CONSOLE_STOP_NONE};
    for (const char *c = text; *c; c++) run.lines += *c == '\n';
    consolePaste.open = run.lines > 0, consolePaste.count = 0;
    consoleCommand.mod = mod;
    startConsoleBlockBusy();
    runConsoleLines(&run, text);
    if (run.left) sayConsole(CONSOLE_INK_ERROR, CONSOLE_SAY_NOT_RUN, run.left);
    int takenBack = endConsolePaste();
    endConsoleBusy();
    sayConsoleMade();
    writeLog("console_commands_run", "mod=%s ran=%d failed_line=%d not_run=%d taken_back=%d", modName(mod), run.ran, run.failed, run.left, takenBack);
    return 1;
}
