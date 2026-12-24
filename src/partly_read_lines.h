#pragma once

#define PARTLY_READ_ROWS      10
#define PARTLY_READ_TEXT      160
#define PARTLY_READ_FILE_MAX  128
#define PARTLY_READ_ROW_SIZE  320
#define PARTLY_READ_TIP_SIZE  512

enum {
    READ_AS_NUMBER,
    READ_AS_WORD,
    READ_AS_WEAPON_FLAG,
    READ_AS_REANIMATE,
    READ_AS_EVENT_NUMBER,
    READ_AS_NAME,
};

enum {
    GAMES_OWN_LINE,
    COE5SE_FORM,
};

typedef struct {
    char mod[MOD_NAME_MAX], file[PARTLY_READ_FILE_MAX], word[32], text[PARTLY_READ_TEXT];
    int line;
} PartlyReadLine;
static PartlyReadLine *partlyReadLines;
static int partlyReadCount, partlyReadCapacity;

static void variableFileNow(char *out, size_t size);

static const char *partlyReadWhy(const char *reason) {
    static const char *const WHY[][2] = {
        {"bad_kind", "not a corpse type"},         {"unknown_corpse_kind", "no corpse type of that name"},
        {"not_one_kind", "one corpse type only"},  {"not_humanoid", "not a humanoid corpse type"},
        {"not_animal", "not an animal corpse type"}, {"custom_kind", "a vanilla corpse type only"},
        {"bad_value", "number out of range"},      {"bad_dice", "not dice"},
        {"no_number", "no number"},                {"number_not_first", "the number goes first"},
        {"no_corpse_type_here", "no corpse type here"},  {"no_monster_name", "no monster's name"},
        {"unknown_monster", "no monster of that name"}, {"text_after_name", "nothing after the monster's name"},
        {"unknown_path", "no magic path of that name"},
        {"text_after_path", "nothing after the magic path"}, {"no_path", "no magic path"},
    };
    for (size_t i = 0; i < sizeof WHY / sizeof WHY[0]; i++)
        if (!strcmp(WHY[i][0], reason)) return WHY[i][1];
    return "the rest not read";
}

static int splitGameNumber(const char *text, char *number, size_t size) {
    int quoted = 0, state = 0, rest = 0;
    for (const char *c = text; *c; c++) {
        if (*c == '"') quoted = !quoted, rest = 1;
        int digit = !quoted && ((*c >= '0' && *c <= '9') || *c == '-');
        if (digit && (state == 2 || (state == 1 && *c == '-'))) rest = 1;
        if (digit && !state) state = 1;
        if (!digit && state == 1) state = 2;
        if (isalpha((unsigned char)*c) || (unsigned char)*c >= 0x80) rest = 1;
    }
    if (state) snprintf(number, size, "%lld", gameFirstNumber(text));
    else number[0] = '\0';
    return rest;
}

static int holdsWords(const char *text) {
    for (; *text; text++)
        if (*text == '"' || isalpha((unsigned char)*text) || (unsigned char)*text >= 0x80) return 1;
    return 0;
}

static int holdsGameNumber(const char *text) {
    char number[24];
    splitGameNumber(text, number, sizeof number);
    return number[0] != '\0';
}

static const char *corpseNumberProblem(const char *text) {
    if (!holdsGameNumber(text)) return "no_number";
    text += strspn(text, " \t");
    return (*text >= '0' && *text <= '9') || *text == '-' ? "bad_kind" : "number_not_first";
}

static int consoleTakesProblem(const char *text);

static void notePartlyReadLine(const char *mod, const char *file, int line, const char *word, const char *text, int as, const char *reason) {
    for (int i = 0; i < partlyReadCount; i++) {
        const PartlyReadLine *p = &partlyReadLines[i];
        if (p->line == line && !strcmp(p->word, word) && !strcmp(p->file, file) && !strcmp(p->mod, mod)) return;
    }
    char number[24], readAs[128], row[PARTLY_READ_TEXT];
    splitGameNumber(text, number, sizeof number);
    if (as == READ_AS_WORD || as == READ_AS_WEAPON_FLAG) snprintf(readAs, sizeof readAs, "%.31s", word);
    else if (as == READ_AS_REANIMATE) snprintf(readAs, sizeof readAs, "reanimate");
    else if (as == READ_AS_NAME) {
        const char *open = strchr(text, '"'), *close = open ? strchr(open + 1, '"') : NULL;
        snprintf(readAs, sizeof readAs, "%.31s %.*s", word, close ? (int)(close + 1 - open) : 0, close ? open : "");
    } else if (number[0]) snprintf(readAs, sizeof readAs, "%.31s %s", word, number);
    else snprintf(readAs, sizeof readAs, "%.31s with no number", word);
    while (*text == ' ' || *text == '\t') text++;
    int len = (int)strcspn(text, "\r\n");
    while (len && (text[len - 1] == ' ' || text[len - 1] == '\t')) len--;
    if (len > 48) len = 48;
    if (snprintf(row, sizeof row, "%.31s %.*s read as %s: %s", word, len, text, readAs, partlyReadWhy(reason)) >= (int)sizeof row) endAtWholeLetter(row, sizeof row);
    writeLogWarning("c5m_read_in_part", "call=%s mod=%s reason=%s line=%d file=%s text=%.*s read_as=%s", word, mod[0] ? mod : "-", reason, line, file,
                    len, text, readAs);
    if (consoleTakesProblem(row)) return;
    if (!growList((void **)&partlyReadLines, &partlyReadCapacity, partlyReadCount + 1, sizeof *partlyReadLines)) return;
    PartlyReadLine *p = &partlyReadLines[partlyReadCount++];
    p->line = line;
    snprintf(p->mod, sizeof p->mod, "%s", mod);
    snprintf(p->file, sizeof p->file, "%s", file);
    snprintf(p->word, sizeof p->word, "%s", word);
    snprintf(p->text, sizeof p->text, "%s", row);
}

static void partlyReadFileNow(const char *mod, char *out, size_t size) {
    variableFileNow(out, size);
    if (!out[0]) snprintf(out, size, "%.79s%s", mod, MOD_FILE_SUFFIX);
}

static int gameHasRecordFor(int as) {
    if (as == READ_AS_EVENT_NUMBER) return 1;
    if (as == READ_AS_WEAPON_FLAG) return (int)G32(RVA_WEAPON_CURRENT) >= 0;
    return (int)G32(RVA_MONSTER_CURRENT) >= 0 || (int)G32(RVA_RITUAL_CURRENT) >= 0 || (int)G32(RVA_ITEM_CURRENT) >= 0;
}

static const char *gameReadsLine(const char *line, size_t len, const char *mod, int whose, int as, const char *reason) {
    char word[32], number[24], file[PARTLY_READ_FILE_MAX];
    const char *text = line + len;
    snprintf(word, sizeof word, "%.*s", (int)(len < sizeof word ? len : sizeof word - 1), line);
    if (!gameHasRecordFor(as)) {
        if (whose == GAMES_OWN_LINE) return line;
        refuseC5mLine(word, mod, reason, "line=%d text=%.80s", G32(RVA_MOD_LINE), text);
        return NULL;
    }
    int more = splitGameNumber(text, number, sizeof number) || ((as == READ_AS_WORD || as == READ_AS_WEAPON_FLAG) && number[0]);
    if (!more) return line;
    partlyReadFileNow(mod, file, sizeof file);
    notePartlyReadLine(mod, file, G32(RVA_MOD_LINE), word, text, as, reason);
    return line;
}

static void partlyReadBeforePass(int level) {
    if (level == 2) partlyReadCount = 0;
}

#define PARTLY_READ_TIP_FORMAT(log) "%.79s (%.127s), line %d: %s. The game's reading kept; see " log "."

static void drawPartlyReadLines(void) {
    if (!partlyReadCount) return;
    sectionBegin();
    sectionHeader("Lines read in part");
    char row[PARTLY_READ_ROW_SIZE], tip[PARTLY_READ_TIP_SIZE], label[80];
    for (int i = 0; i < partlyReadCount && i < PARTLY_READ_ROWS; i++) {
        const PartlyReadLine *p = &partlyReadLines[i];
        snprintf(row, sizeof row, "%s line %d: %s", p->file, p->line, p->text);
        textButton(0, row);
        if (p->mod[0]) modDisplayName(p->mod, label, sizeof label);
        else snprintf(label, sizeof label, "%.79s", p->file);
        snprintf(tip, sizeof tip, PARTLY_READ_TIP_FORMAT(LOG_SHOWN_PATH), label, p->file, p->line, p->text);
        tooltip(tip);
    }
    if (partlyReadCount > PARTLY_READ_ROWS) {
        snprintf(row, sizeof row, LEFT_OUT_MORE_FORMAT(LOG_SHOWN_PATH), partlyReadCount - PARTLY_READ_ROWS);
        textButton(0, row);
    }
    sectionEnd();
}
