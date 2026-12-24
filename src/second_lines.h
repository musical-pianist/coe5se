#pragma once

static const char *spellModName(int mod);
static int spellWordIs(const char *line, size_t len, const char *word);

enum { SECOND_NONE, SECOND_RAISE, SECOND_REANIMATE, SECOND_HEAL, SECOND_CLEAR_CENTER, SECOND_FONT, SECOND_GROUND, SECOND_KINDS };
static const struct { const char *word, *missing; } SECOND_LINES[SECOND_KINDS] = {
    [SECOND_NONE] = {"", NULL},
    [SECOND_RAISE] = {"raiseinto", "no_raiseinto"},
    [SECOND_REANIMATE] = {"reanimateinto", "no_reanimateinto"},
    [SECOND_HEAL] = {"bypassnoheal", NULL},
    [SECOND_CLEAR_CENTER] = {"terrainclearcenter", NULL},
    [SECOND_FONT] = {"fontlanguage", NULL},
    [SECOND_GROUND] = {"spr", NULL},
};

static struct {
    int kind;
    int index;
    int mod, line;
    unsigned int file;
    const char *word;
    char text[64];
} firstLine;

static void openFirstLine(int kind, int index, const char *word, const char *args, int mod) {
    firstLine.kind = kind, firstLine.index = index, firstLine.word = word, firstLine.mod = mod;
    firstLine.line = G32(RVA_MOD_LINE), firstLine.file = modFileNow();
    snprintf(firstLine.text, sizeof firstLine.text, "%.63s", args);
}

static int isUnderFirstLine(int kind, int mod) { return firstLine.kind == kind && firstLine.mod == mod && firstLine.file == modFileNow(); }

static void closeFirstLine(void) {
    const char *missing = SECOND_LINES[firstLine.kind].missing;
    if (missing && firstLine.index < 0) refuseC5mLine(firstLine.word, spellModName(firstLine.mod), missing, "line=%d text=%.63s", firstLine.line, firstLine.text);
    firstLine.kind = SECOND_NONE;
}

static void secondLineHook(const char *line, size_t len, int mod, int level) {
    if (level != 2 || !firstLine.kind) return;
    if (!spellWordIs(line, len, SECOND_LINES[firstLine.kind].word) || !isUnderFirstLine(firstLine.kind, mod)) closeFirstLine();
}

static void secondLinesBeforePass(int level) {
    if (level == 2) firstLine.kind = SECOND_NONE;
}

static void secondLinesAfterPass(int level) {
    if (level == 2) closeFirstLine();
}
