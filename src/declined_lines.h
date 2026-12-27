#pragma once

// ---- The game's block a line is in --------------------------------------------------------------
enum { DECLINED_NO_BLOCK = -1, DECLINED_TERRAIN_GROUP = -2 };
static int declinedGameBlock(const char *line, size_t len, int mod, int level) {
    static const struct { const char *word; int kind; } OPENERS[] = {
        {"newmonster", RECORD_MONSTER}, {"selectmonster", RECORD_MONSTER}, {"newitem", RECORD_ITEM}, {"selectitem", RECORD_ITEM},
        {"newweapon", RECORD_WEAPON}, {"selectweapon", RECORD_WEAPON}, {"newritual", RECORD_RITUAL}, {"selectritual", RECORD_RITUAL},
        {"selectterr", RECORD_TERRAIN}, {"selectterrgroup", DECLINED_TERRAIN_GROUP},
    };
    static int kind = DECLINED_NO_BLOCK, blockMod = -1, blockLevel = -1;
    if (mod != blockMod || level != blockLevel) kind = DECLINED_NO_BLOCK;
    blockMod = mod, blockLevel = level;
    for (size_t i = 0; i < sizeof OPENERS / sizeof OPENERS[0]; i++)
        if (spellWordIs(line, len, OPENERS[i].word)) kind = OPENERS[i].kind;
    return kind;
}

static int declinedClassBlockLine(const char *line, size_t len, int mod, int level) {
    static int named, blockMod = -1, blockLevel = -1;
    if (mod != blockMod || level != blockLevel) named = 0;
    blockMod = mod, blockLevel = level;
    const char *args = line + len;
    skipSpaces(&args);
    if (level == 2 && spellWordIs(line, len, SELECTCLASS_WORD) && *args == '"') return named = 1;
    if (startsC5mBlock(line, len)) named = 0;
    return named;
}

// ---- Lines the game would stop at, or read as something else ------------------------------------
static int declinedFlagOffLine(const char *line, size_t len, int kind) {
    if (!isFlagOff(line + len)) return 0;
    if (gameFlagWord(line, len)) return 1;
    for (size_t i = 0; i < sizeof RECORD_WORDS / sizeof RECORD_WORDS[0]; i++)
        if (RECORD_WORDS[i].record == kind && spellWordIs(line, len, RECORD_WORDS[i].word)) return RECORD_WORDS[i].kind == WORD_FLAG;
    return 0;
}

static int declinedNamedLine(const char *line, size_t len) {
    static const char *const KINDS[] = {"reanimate", "mutate", "raisedead", "raiseanimals"};
    const char *args = line + len;
    skipSpaces(&args);
    if (!strchr(args, '"')) return 0;
    int number = *args == '-' || isdigit((unsigned char)*args);
    if (spellWordIs(line, len, "putcorpses")) return number;
    for (size_t i = 0; i < sizeof KINDS / sizeof KINDS[0]; i++)
        if (spellWordIs(line, len, KINDS[i])) return !number;
    if (*args != '"') return 0;
    for (size_t i = 0; i < sizeof PATH_FIRST_WORDS / sizeof PATH_FIRST_WORDS[0]; i++)
        if (spellWordIs(line, len, PATH_FIRST_WORDS[i])) return 1;
    return spellWordIs(line, len, SPLIT_WORD);
}

static int declinedCommanderLocLine(const char *line, size_t len, int kind) {
    const char *args = line + len;
    long long place;
    if (kind != RECORD_RITUAL || !spellWordIs(line, len, "randomloc")) return 0;
    skipSpaces(&args);
    if (!readSpellNumber(&args, &place) || place != RANDOMLOC_COMMANDER) return 0;
    skipSpaces(&args);
    return startsScryPlayer(args);
}

static int declinedWordHere(const char *line, size_t len, int kind) {
    if (kind == RECORD_ITEM && itemBlockWord(line, len)) return 1;
    if ((kind == RECORD_ITEM || kind == RECORD_RITUAL) && spellWordIs(line, len, SPELLWEAPON_WORD)) return 1;
    for (int w = 0; w < MOVE_WORD_COUNT; w++)
        if ((kind == RECORD_MONSTER || kind == RECORD_ITEM) && spellWordIs(line, len, MOVE_WORDS[w].word)) return 1;
    return 0;
}

// ---- Words a newer game learned ----------------------------------------------------------------
static int gameLearnedWord(const char *word) {
    static struct { char word[64]; int learned; } asked[256];
    static int count;
    if (!gameDataUntrusted || !strncmp(word, "needs_", 6)) return 0;
    char lower[64];
    size_t n = 0;
    for (; word[n] && n + 1 < sizeof lower; n++) lower[n] = (char)tolower((unsigned char)word[n]);
    lower[n] = '\0';
    for (int i = 0; i < count; i++)
        if (!strcmp(asked[i].word, lower)) return asked[i].learned;
    int learned = isGameImageString(gameBase, lower);
    if (count < (int)(sizeof asked / sizeof asked[0])) {
        snprintf(asked[count].word, sizeof asked[0].word, "%s", lower);
        asked[count++].learned = learned;
    }
    return learned;
}

static int commandLineNeedsCoe5se(const char *line, int mod, int level) {
    char word[64];
    size_t len = strcspn(line, " \t");
    snprintf(word, sizeof word, "%.*s", (int)(len < sizeof word ? len : sizeof word - 1), line);
    int kind = declinedGameBlock(line, len, mod, level);
    int blockLine = declinedClassBlockLine(line, len, mod, level) | declinedSpellPathLine(word, mod, level) | declinedSpellLine(word, mod, level) |
                    declinedPlaneLine(line, len, mod, level) | declinedSpritePackLine(line, len, mod, level) | declinedAfflictionLine(line, len, mod, level) |
                    declinedLookLine(line, len, mod, level) |
                    declinedBlessPoolLine(line, len, mod, level) | declinedTerrainRecruitLine(line, len, mod, level);
    int named = isHomePlaneNameLine(line, len) || declinedOffsetNameLine(line, len, level) || declinedNameListLine(line, len, level) ||
                isNamedEnchantLine(line, len, level) || declinedFactionNameLine(line, len);
    int content = level == 2 && (declinedFlagOffLine(line, len, kind) || declinedNamedLine(line, len) ||
                                declinedCommanderLocLine(line, len, kind) || declinedWordHere(line, len, kind));
    return word[0] && (blockLine || named || content || (!isGameWord(word) && !gameLearnedWord(word)));
}

// ---- Events -------------------------------------------------------------------------------------
static int isTypedCorpseEventLine(const char *line) {
    static const char *const WORDS[] = {"+mincorpses", "-mincorpses", "removecorpses"};
    size_t len = strcspn(line, " \t");
    for (size_t i = 0; i < sizeof WORDS / sizeof WORDS[0]; i++) {
        if (!spellWordIs(line, len, WORDS[i])) continue;
        const char *args = line + len;
        long long number;
        int mask;
        skipSpaces(&args);
        if (!readSpellNumber(&args, &number)) return 0;
        skipSpaces(&args);
        return *args == '"' || readCorpseKinds(&args, &mask);
    }
    return 0;
}

static const char *declinedEventWord(const char *line, int level) {
    size_t len = strcspn(line, " \t");
    if (isSettingLine(line)) return line[0] == '+' ? "+setting" : "-setting";
    if (isEventLogicWord(line)) return "or";
    if (declinedPlaneEventLine(line)) return "plane";
    if (declinedFactionNameLine(line, len)) return "faction";
    if (eventPortalWord(line)) return eventPortalWord(line);
    if (isNamedAfflictionEventLine(line)) return "makeaff";
    if (level == 3 && spellWordIs(line, len, SPELLWEAPON_WORD)) return SPELLWEAPON_WORD;
    if (isTypedCorpseEventLine(line)) return line[0] == 'r' ? "removecorpses" : "mincorpses";
    if (spellWordIs(line, len, "putcorpses")) return "putcorpses";
    if (spellWordIs(line, len, "addstring")) return "addstring";
    return NULL;
}

static const char *eventWordNeedingCoe5se(const char *line, int level, int *inEvent) {
    if (eventWordIs(line, "playerevent") || eventWordIs(line, "squareevent")) *inEvent = 1;
    if (eventWordIs(line, "endevent")) *inEvent = 0;
    return *inEvent ? declinedEventWord(line, level) : NULL;
}

// ---- A mod's .c5m -------------------------------------------------------------------------------
static char *trimmedC5mLine(char *line) {
    line[strcspn(line, "#")] = '\0';
    line += strspn(line, " \t\r\n");
    for (size_t n = strlen(line); n && strchr(" \t\r\n", line[n - 1]);) line[--n] = '\0';
    return line;
}

static int c5mFileNeedsCoe5se(const char *path, int file, char *word, size_t size) {
    static char line[MOD_LINE_MAX];
    int inEvent = 0, needs = 0;
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    while (!needs && fgets(line, sizeof line, f)) {
        const char *text = trimmedC5mLine(line), *event = eventWordNeedingCoe5se(text, 3, &inEvent);
        needs = event || (!inEvent && commandLineNeedsCoe5se(text, file, 2));
        if (needs) snprintf(word, size, "%.*s", (int)strcspn(text, " \t"), text);
    }
    fclose(f);
    return needs;
}
