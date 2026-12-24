// ---- Tab on a .c5m line --------------------------------------------------------------------------------
#pragma once

static const struct { int kind; const char *words; } CONSOLE_EVENT_NAMES[] = {
    {RECORD_MONSTER, "newunits addstring minunits minunitshere hasunit hasunithere killunit promote promoteunits"},
    {RECORD_ITEM, "newitem hasitem hasitemhere removeitem"},
    {CONSOLE_KIND_AFFLICTION, "makeaff cureoneaff hasaffunithere"},
};

static size_t consoleRowStart(const char *text, size_t cursor) {
    size_t at = cursor, prefix = sizeof SIDECAR_LINE_PREFIX - 1;
    while (at && text[at - 1] != '\n') at--;
    while (at < cursor && isspace((unsigned char)text[at])) at++;
    if (cursor - at >= prefix && !strncmp(text + at, SIDECAR_LINE_PREFIX, prefix)) at += prefix;
    while (at < cursor && isspace((unsigned char)text[at])) at++;
    return at;
}

static int consoleNameKind(const char *word, int n) {
    if (consoleSelection.kind == CONSOLE_KIND_EVENT) {
        for (size_t i = 0; i < sizeof CONSOLE_EVENT_NAMES / sizeof CONSOLE_EVENT_NAMES[0]; i++)
            if (wordsHold(CONSOLE_EVENT_NAMES[i].words, word + (word[0] == '+' || word[0] == '-'))) return CONSOLE_EVENT_NAMES[i].kind;
        return -1;
    }
    const char *args;
    int fits, group = consoleWordRule(word, consoleSelection.kind, &args, &fits);
    const ConsoleWords *first = consoleWordsRow(word, -1);
    if (group == CONSOLE_WORD_SELECT) return n || !strncmp(word, "new", 3) || first->args[0] == '#' ? -1 : consoleRowKind(first);
    if (!args[0] && first) args = first->args;
    for (; *args; args++) {
        int kind = consoleArgKind(*args);
        if (kind < 0 && !strchr("sxf", *args)) continue;
        if (!n--) return kind;
    }
    return -1;
}

static const char *findConsoleNamePart(const char *name, const char *part, size_t n) {
    for (; *name; name++)
        if (!_strnicmp(name, part, n)) return name;
    return NULL;
}

static int completeConsoleCommandName(size_t end, size_t to) {
    const char *text = console.input.text;
    size_t row = consoleRowStart(text, end), from = 0;
    int quotes = 0;
    for (size_t i = row; i < end; i++)
        if (text[i] == '"') quotes++, from = i + 1;
    if (quotes % 2 == 0) return 0;
    char word[48];
    size_t n = strcspn(text + row, " \t\"");
    if (n >= sizeof word) return 0;
    snprintf(word, sizeof word, "%.*s", (int)n, text + row);
    int kind = consoleNameKind(word, quotes / 2);
    if (kind < 0) return 0;
    if (consoleSelection.kind == CONSOLE_KIND_EVENT)
        for (size_t i = from; i < end; i++)
            if (text[i] == '*' || text[i] == '&') from = i + 1 + strspn(text + i + 1, " ");
    if (from > end) from = end;
    size_t typed = end - from;
    ConsoleCompletion c = {.count = 0};
    const char *name;
    int starts = 1;
    for (int i = 0; (name = consoleRecordName(kind, i)); i++) {
        const char *at = name[0] ? findConsoleNamePart(name, text + from, typed) : NULL;
        if (!at) continue;
        keepConsoleCompletion(&c, name, strlen(name));
        starts &= at == name;
    }
    qsort(c.names, (size_t)c.count, sizeof c.names[0], compareConsoleNames);
    size_t shared = c.count ? strlen(c.names[0]) : 0;
    for (int i = 1; i < c.count; i++) {
        size_t k = 0;
        while (k < shared && tolower((unsigned char)c.names[i][k]) == tolower((unsigned char)c.names[0][k])) k++;
        shared = k;
    }
    console.input.marked = 0;
    if (c.count == 1 && !c.more) {
        char whole[CONSOLE_RECORD_NAME_BYTES + 2];
        snprintf(whole, sizeof whole, "%.*s%s", CONSOLE_RECORD_NAME_BYTES, c.names[0], text[to] == '"' ? "" : "\"");
        editConsoleInput(CONSOLE_EDIT_WHOLE, from, to, whole, strlen(whole));
    } else if (starts && shared > typed && !c.more) editConsoleInput(CONSOLE_EDIT_WHOLE, from, to, c.names[0], shared);
    else if (c.count) listConsoleCompletions(&c);
    dropConsoleCompletions(&c);
    return 1;
}

static void eachConsoleListWord(const char *words, void (*take)(void *context, const char *word), void *context) {
    for (const char *at = words; *at;) {
        size_t length = strcspn(at, " /");
        char word[48];
        if (length && length < sizeof word) {
            snprintf(word, sizeof word, "%.*s", (int)length, at);
            take(context, word);
        }
        at += length + (at[length] != 0);
    }
}

static void eachConsoleCommandWord(int rest, void (*take)(void *context, const char *word), void *context) {
    int kinds[] = {consoleSelection.kind, consoleSelection.outerKind}, event = consoleSelection.kind == CONSOLE_KIND_EVENT;
    for (int i = 0; i < CONSOLE_WORDS_COUNT; i++) {
        const ConsoleWords *w = &CONSOLE_WORDS[i];
        int alone = w->group == CONSOLE_WORD_SELECT || w->group == CONSOLE_WORD_EVENT || w->group == CONSOLE_WORD_INCLUDE || w->group == CONSOLE_WORD_ANYWHERE ||
                    ((w->group == CONSOLE_WORD_NEXT_GAME || w->group == CONSOLE_WORD_FILE) && !w->kinds[0]);
        int ofRecord = w->group != CONSOLE_WORD_SELECT && (consoleRowTakesKind(w, kinds[0]) || consoleRowTakesKind(w, kinds[1]));
        if (event ? w->group == CONSOLE_WORD_IN_EVENT : (rest && alone) || (ofRecord && w->group != CONSOLE_WORD_IN_EVENT)) eachConsoleListWord(w->words, take, context);
    }
    for (int k = 0; k < 2; k++) {
        if (kinds[k] < 0 || kinds[k] > RECORD_RITUAL) continue;
        for (size_t i = 0; i < sizeof RECORD_WORDS / sizeof RECORD_WORDS[0]; i++)
            if (RECORD_WORDS[i].record == kinds[k]) take(context, RECORD_WORDS[i].word);
        if (kinds[k] == RECORD_MONSTER || kinds[k] == RECORD_ITEM || kinds[k] == RECORD_RITUAL)
            for (size_t i = 0; i < sizeof RITUAL_EFFECT_NAMES / sizeof RITUAL_EFFECT_NAMES[0]; i++) eachConsoleListWord(RITUAL_EFFECT_NAMES[i].name, take, context);
    }
}

typedef struct { ConsoleCompletion *c; const char *start; size_t n; } ConsoleWordStart;
static void keepConsoleCommandWord(void *context, const char *word) {
    const ConsoleWordStart *w = context;
    if (!strncmp(word, w->start, w->n)) keepConsoleCompletion(w->c, word, strlen(word));
}
static void gatherConsoleCommandWords(ConsoleCompletion *c, const char *line, size_t cursor) {
    size_t row = consoleRowStart(line, cursor), n = cursor - row;
    ConsoleWordStart start = {c, line + row, n};
    eachConsoleCommandWord(n > 0, keepConsoleCommandWord, &start);
}

static void eachConsoleMeantWord(void (*take)(void *context, const char *word), void *context) {
    eachConsoleCommandWord(1, take, context);
    if (consoleSelection.kind >= 0) return;
    for (int i = 0; i < CONSOLE_WORDS_COUNT; i++)
        if (CONSOLE_WORDS[i].kinds[0]) eachConsoleListWord(CONSOLE_WORDS[i].words, take, context);
    for (size_t i = 0; i < sizeof RECORD_WORDS / sizeof RECORD_WORDS[0]; i++) take(context, RECORD_WORDS[i].word);
    for (size_t i = 0; i < sizeof RITUAL_EFFECT_NAMES / sizeof RITUAL_EFFECT_NAMES[0]; i++) eachConsoleListWord(RITUAL_EFFECT_NAMES[i].name, take, context);
}

static void weighConsoleCommandWord(void *context, const char *word) { weighConsoleName(context, word); }
static void listCloseConsoleWords(const char *word) {
    ConsoleCloseNames closest = {.typed = word, .start = 4};
    eachConsoleMeantWord(weighConsoleCommandWord, &closest);
    listConsoleCloseNames(&closest);
}

typedef struct { char bare[CONSOLE_NAME_LETTERS + 1]; int letters, isNear; } ConsoleLoneWord;
static void weighConsoleLoneWord(void *context, const char *word) {
    ConsoleLoneWord *lone = context;
    char bare[CONSOLE_NAME_LETTERS + 1];
    if (bareConsoleName(word, bare)) lone->isNear |= !strncmp(bare, lone->bare, 5) || consoleNameDistance(bare, lone->bare) <= lone->letters / 4;
}
static int isNearConsoleCommand(const char *word) {
    ConsoleLoneWord lone = {.isNear = 0};
    lone.letters = bareConsoleName(word, lone.bare);
    eachConsoleMeantWord(weighConsoleLoneWord, &lone);
    return lone.isNear;
}
