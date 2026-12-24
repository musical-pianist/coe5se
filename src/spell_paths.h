#pragma once

#define VANILLA_SPELL_PATH_COUNT  70
#define SPELL_PATH_NAME_MAX       32
#define NEWSPELLPATH_WORD         "newspellpath"
#define SELECTSPELLPATH_WORD      "selectspellpath"
#define SPELL_PATH_LINE_MAX       1024

static struct {
    int state;
    int writable;
    const char *shipped[VANILLA_SPELL_PATH_COUNT];
    char (*unnamed)[16];
    int added;
    int changed;
    int open, selected, selectedMod;
    const char *declared[SPELL_PATH_COUNT];
    char line[SPELL_PATH_LINE_MAX];
} spellPaths = {.selected = -1};

static const char **spellPathNames(void) {
    return spellPathsExpanded ? spellPathCopy : (const char **)(gameBase + RVA_SPELL_PATH_NAMES);
}

static int spellPathTableReady(void) {
    if (spellPaths.state) return spellPaths.state > 0;
    const char **names = spellPathNames();
    int size = spellPathTableSize();
    for (int p = 1; p < size; p++)
        if ((p < VANILLA_SPELL_PATH_COUNT) != (names[p] != NULL)) {
            spellPaths.state = -1;
            writeLogError("spell_path_table_unexpected", "reason=unexpected_path path=%d", p);
            return 0;
        }
    if (size > VANILLA_SPELL_PATH_COUNT) {
        spellPaths.unnamed = calloc((size_t)(size - VANILLA_SPELL_PATH_COUNT), sizeof *spellPaths.unnamed);
        if (!spellPaths.unnamed) {
            spellPaths.state = -1;
            writeLogError("spell_path_table_unexpected", "reason=out_of_memory paths=%d", size);
            return 0;
        }
    }
    memcpy(spellPaths.shipped, names, VANILLA_SPELL_PATH_COUNT * sizeof(const char *));
    for (int p = VANILLA_SPELL_PATH_COUNT; p < size; p++)
        snprintf(spellPaths.unnamed[p - VANILLA_SPELL_PATH_COUNT], sizeof spellPaths.unnamed[0], "Path %d", p);
    spellPaths.state = 1;
    spellPaths.changed = 1;
    return 1;
}

static int spellPathTableWritable(void) {
    if (spellPathsExpanded) return 1;
    if (!spellPaths.writable)
        spellPaths.writable = makeGameDataWritable(spellPathNames(), GAME_SPELL_PATH_COUNT * sizeof(const char *)) ? 1 : -1;
    return spellPaths.writable > 0;
}

static void resetSpellPaths(const char *reason) {
    spellPaths.selected = -1;
    spellPaths.open = 0;
    if (!spellPaths.state) spellPathTableReady();
    if (!spellPaths.changed && !spellPaths.added) return;
    if (!spellPathTableReady() || !spellPathTableWritable()) return;
    const char **names = spellPathNames();
    memcpy(names, spellPaths.shipped, VANILLA_SPELL_PATH_COUNT * sizeof(const char *));
    for (int p = VANILLA_SPELL_PATH_COUNT; p < spellPathTableSize(); p++) names[p] = spellPaths.unnamed[p - VANILLA_SPELL_PATH_COUNT];
    memset(spellPaths.declared, 0, sizeof spellPaths.declared);
    if (spellPaths.added) writeLog("spell_paths_reset", "removed=%d reason=%s", spellPaths.added, reason);
    spellPaths.added = 0;
    spellPaths.changed = 0;
    resetContentOriginPaths();
}

static const char *spellPathStableName(int path) {
    if (path < 1 || path >= spellPathTableSize() || !spellPathTableReady()) return NULL;
    if (path < VANILLA_SPELL_PATH_COUNT) return spellPaths.shipped[path];
    const char *made = spellPaths.declared[path];
    return made ? made : spellPathNames()[path];
}

static int spellPathByName(const char *name) {
    if (!name[0] || !spellPathTableReady()) return -1;
    const char **names = spellPathNames();
    for (int p = 1; p < spellPathTableSize(); p++) {
        if (p >= VANILLA_SPELL_PATH_COUNT && names[p] == spellPaths.unnamed[p - VANILLA_SPELL_PATH_COUNT]) continue;
        if (names[p] && !_stricmp(names[p], name)) return p;
    }
    return -1;
}

static int spellPathMadeAs(const char *name, int game) {
    int path = spellPathByName(name);
    if (path > 0 || !name[0] || !spellPathTableReady()) return path;
    for (int p = 1; p < spellPathTableSize(); p++) {
        const char *made = p >= VANILLA_SPELL_PATH_COUNT ? spellPaths.declared[p] : game ? spellPaths.shipped[p] : NULL;
        if (made && !_stricmp(made, name)) return p;
    }
    return -1;
}

static int readSpellPathName(const char *word, const char *args, int mod, char *name, size_t size) {
    const char *p = args;
    int len = readSpellQuoted(&p, name, size);
    if (len <= 0 || len > SPELL_PATH_NAME_MAX) {
        refuseC5mLine(word, spellModName(mod), len <= 0 ? "no_name" : "name_too_long", "line=%d text=%.60s", G32(RVA_MOD_LINE), args);
        noteSpellProblem(mod, G32(RVA_MOD_LINE), len <= 0 ? "%s needs a name in quotes" : "Name too long for %s, %d characters at most",
                         word, SPELL_PATH_NAME_MAX);
        return 0;
    }
    return 1;
}

static int spellPathWordTakes(const char *word, int mod) {
    const char *reason = !spellPathTableReady() ? "table_unexpected" : !spellPathTableWritable() ? "table_not_writable" : NULL;
    if (!reason) return 1;
    refuseC5mLine(word, spellModName(mod), reason, "line=%d", G32(RVA_MOD_LINE));
    noteSpellProblem(mod, G32(RVA_MOD_LINE), "Magic path names not changed on this game version");
    return 0;
}

static void newspellpathLine(const char *args, int mod, int level) {
    if (level != 2) return;
    finishSpellBlock();
    clearParserCurrentRecords();
    spellPaths.open = 0;
    char name[SPELL_PATH_NAME_MAX + 2];
    if (!readSpellPathName(NEWSPELLPATH_WORD, args, mod, name, sizeof name) || !spellPathWordTakes(NEWSPELLPATH_WORD, mod)) return;
    int existing = spellPathMadeAs(name, 0);
    if (existing > 0) {
        writeLog("spell_path_shared", "mod=%s number=%d name=%s line=%d", spellModName(mod), existing, name, G32(RVA_MOD_LINE));
        return;
    }
    int number = VANILLA_SPELL_PATH_COUNT + spellPaths.added;
    if (number >= spellPathCount()) {
        refuseC5mLine(NEWSPELLPATH_WORD, spellModName(mod), "no_free_path", "line=%d name=%s", G32(RVA_MOD_LINE), name);
        noteTableLeftOut(LEFT_OUT_SPELL_PATHS, spellModName(mod));
        return;
    }
    const char *kept = keptSpellName(name);
    if (!kept) {
        refuseC5mLine(NEWSPELLPATH_WORD, spellModName(mod), "out_of_memory", "line=%d name=%s", G32(RVA_MOD_LINE), name);
        return;
    }
    spellPathNames()[number] = spellPaths.declared[number] = kept;
    spellPaths.added++;
    noteContentOriginPath(number, mod, 1);
    spellPaths.changed = 1;
    writeLog("spell_path_added", "mod=%s number=%d name=%s line=%d", spellModName(mod), number, name, G32(RVA_MOD_LINE));
}

static void selectspellpathLine(const char *args, int mod, int level) {
    if (level != 2) return;
    finishSpellBlock();
    clearParserCurrentRecords();
    spellPaths.open = 1, spellPaths.selected = -1, spellPaths.selectedMod = mod;
    if (!spellPathWordTakes(SELECTSPELLPATH_WORD, mod)) return;
    const char *p = args;
    skipSpaces(&p);
    long long number = -1;
    char name[SPELL_PATH_NAME_MAX + 2] = "";
    if (*p == '"') {
        if (readSpellQuoted(&p, name, sizeof name) > 0) number = spellPathMadeAs(name, 1);
    } else if (!readSpellNumber(&p, &number) || number < 1 || number >= spellPathCount()) {
        number = -1;
    }
    if (number < 1) {
        refuseC5mLine(SELECTSPELLPATH_WORD, spellModName(mod), name[0] ? "unknown_path" : "bad_path", "line=%d text=%.40s",
                      G32(RVA_MOD_LINE), args);
        noteSpellProblem(mod, G32(RVA_MOD_LINE), "%s needs a magic path's name or number (1 to %d)", SELECTSPELLPATH_WORD,
                         spellPathCount() - 1);
        return;
    }
    spellPaths.selected = (int)number;
}

static void spellPathNameLine(const char *args, int mod) {
    int number = spellPaths.selected;
    if (number < 0) {
        refuseC5mLine("name", spellModName(mod), "no_spell_path", "line=%d text=%.60s", G32(RVA_MOD_LINE), args);
        return;
    }
    char name[SPELL_PATH_NAME_MAX + 2];
    if (!readSpellPathName("name", args, mod, name, sizeof name)) return;
    const char *kept = keptSpellName(name);
    if (!kept) {
        refuseC5mLine("name", spellModName(mod), "out_of_memory", "line=%d name=%s", G32(RVA_MOD_LINE), name);
        return;
    }
    spellPathNames()[number] = kept;
    spellPaths.changed = 1;
    noteContentOriginPath(number, mod, 0);
    writeLog("spell_path_renamed", "mod=%s number=%d name=%s line=%d", spellModName(mod), number, name, G32(RVA_MOD_LINE));
}

static const char *const PATH_FIRST_WORDS[] = {
    "spellweapon", "spellweaponbonus", "spellweapon50", "spellweapon50s", "spellweaponsingle",
    "pathboost", "newspell1", "newspell2", "newspell3", "tripleentityspellpath",
};

static const char *const CHECKED_PATH_WORDS[] = {
    "spellweapon", "spellweaponbonus", "spellweapon50", "spellweapon50s", "spellweaponsingle", "pathboost",
};

static int rawPathNumberTakes(const char *line, size_t len, const char *args, int mod) {
    int checked = 0;
    for (size_t i = 0; i < sizeof CHECKED_PATH_WORDS / sizeof CHECKED_PATH_WORDS[0]; i++)
        if (spellWordIs(line, len, CHECKED_PATH_WORDS[i])) checked = 1;
    const char *p = args;
    long long number = 0;
    if (!checked || !readSpellNumber(&p, &number) || (number >= 1 && number < spellPathCount())) return 1;
    if (number == 0 && spellWordIs(line, len, "pathboost")) return 1;
    char word[32];
    snprintf(word, sizeof word, "%.*s", (int)(len < sizeof word ? len : sizeof word - 1), line);
    refuseC5mLine(word, spellModName(mod), "bad_path", "line=%d path=%lld", G32(RVA_MOD_LINE), number);
    if (number) noteSpellProblem(mod, G32(RVA_MOD_LINE), "%s needs a magic path's name or number (1 to %d)", word, spellPathCount() - 1);
    else noteSpellProblem(mod, G32(RVA_MOD_LINE), "%s 0 does nothing: a magic path's name or number (1 to %d)", word, spellPathCount() - 1);
    return 0;
}

static int isLearnPathWord(const char *line, size_t len) { return len == 9 && !strncmp(line, "newspell", 8) && line[8] >= '1' && line[8] <= '3'; }

static const char *spellPathLineHook(const char *line, size_t len, int mod, int level) {
    if (level != 2) return line;
    const char *args = line + len;
    while (*args == ' ' || *args == '\t') args++;
    if (spellPaths.open) {
        if (mod == spellPaths.selectedMod && spellWordIs(line, len, "name")) {
            spellPathNameLine(args, mod);
            return NULL;
        }
        spellPaths.open = 0, spellPaths.selected = -1;
        if (isEndLine(line, len) && mod == spellPaths.selectedMod) return NULL;
    }
    if (*args != '"' && isLearnPathWord(line, len))
        return gameReadsLine(line, len, spellModName(mod), GAMES_OWN_LINE, READ_AS_NUMBER, holdsGameNumber(args) ? "text_after_path" : "no_path");
    if (*args != '"') return rawPathNumberTakes(line, len, args, mod) ? line : NULL;
    int pathWord = 0;
    for (size_t i = 0; i < sizeof PATH_FIRST_WORDS / sizeof PATH_FIRST_WORDS[0]; i++)
        if (spellWordIs(line, len, PATH_FIRST_WORDS[i])) pathWord = 1;
    if (!pathWord) return line;
    char word[32], name[SPELL_PATH_NAME_MAX + 2];
    snprintf(word, sizeof word, "%.*s", (int)(len < sizeof word ? len : sizeof word - 1), line);
    const char *rest = args;
    int nameLen = readSpellQuoted(&rest, name, sizeof name);
    int number = nameLen > 0 && nameLen <= SPELL_PATH_NAME_MAX ? spellPathMadeAs(name, 1) : -1;
    if (number < 0 && isLearnPathWord(line, len) && holdsGameNumber(args) && gameHasRecordFor(READ_AS_NUMBER))
        return gameReadsLine(line, len, spellModName(mod), COE5SE_FORM, READ_AS_NUMBER, "unknown_path");
    if (number < 0) {
        refuseC5mLine(word, spellModName(mod), "unknown_path", "line=%d text=%.60s", G32(RVA_MOD_LINE), args);
        noteSpellProblem(mod, G32(RVA_MOD_LINE), "No magic path called '%.40s'", name);
        return NULL;
    }
    const char *gap = isLearnPathWord(line, len) && *rest >= '0' && *rest <= '9' ? " " : "";
    int n = snprintf(spellPaths.line, sizeof spellPaths.line, "%s %d%s%s", word, number, gap, rest);
    if (n < 0 || (size_t)n >= sizeof spellPaths.line) {
        refuseC5mLine(word, spellModName(mod), "line_too_long", "line=%d", G32(RVA_MOD_LINE));
        noteSpellProblem(mod, G32(RVA_MOD_LINE), "%s line too long, %d characters at most", word, SPELL_PATH_LINE_MAX - 1);
        return NULL;
    }
    if (isLearnPathWord(line, len) && (holdsWords(rest) || holdsGameNumber(rest)))
        gameReadsLine(line, len, spellModName(mod), GAMES_OWN_LINE, READ_AS_NAME, "text_after_path");
    return spellPaths.line;
}

static int declinedSpellPathLine(const char *word, int mod, int level) {
    static int afterSelect, lastMod, lastLevel;
    int skip = afterSelect && mod == lastMod && level == lastLevel && !strcmp(word, "name");
    afterSelect = skip || !strcmp(word, SELECTSPELLPATH_WORD);
    lastMod = mod;
    lastLevel = level;
    return skip;
}

static void spellPathWordsInit(void) {
    int words = apiAddModCommand("newspellpath", newspellpathLine) + apiAddModCommand("selectspellpath", selectspellpathLine);
    writeResultLog(words == 2, "spell_path_words_installed", "words=%d of 2", words);
}
