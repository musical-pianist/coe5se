#pragma once

// ---- Event action options ------------------------------------------------------------------------
#define EVENT_OPTIONS_MAX   64

static int gameEventOptionRandom(int n) { return GAME_FN(int (*)(int), RVA_RANDOM)(n); }
static int (*eventOptionRandom)(int n) = gameEventOptionRandom;
typedef int (*EventTextArgFn)(const char *line, int n, char *buf, int size);
typedef int (*EventIntArgFn)(const char *line, int n);
static EventTextArgFn eventOptionTextArg;
static EventIntArgFn eventOptionIntArg;

static int eventOptionTextHooked;

// ---- newunits and its addstring lines ------------------------------------------------------------
static struct {
    int open;
    int count;
    int waiting;
    int running;
    char *text;
    int used, capacity;
    int strings[EVENT_OPTIONS_MAX];
    int line;
    char mod[MOD_NAME_MAX];
    const char *file, *base;
} eventNewunits;

static int keepNewunitsText(const char *text, size_t length) {
    int at = eventNewunits.used;
    if (!growList((void **)&eventNewunits.text, &eventNewunits.capacity, at + (int)length + 1, 1)) return -1;
    memcpy(eventNewunits.text + at, text, length);
    eventNewunits.text[at + (int)length] = '\0';
    eventNewunits.used = at + (int)length + 1;
    return at;
}

static void runWaitingNewunits(int level) {
    if (!eventNewunits.waiting) return;
    eventNewunits.waiting = eventNewunits.open = 0;
    int line = G32(RVA_MOD_LINE);
    if (level != 3 || !G32(RVA_EVENT_STATE) || line < eventNewunits.line) return;
    G32(RVA_MOD_LINE) = eventNewunits.line;
    eventNewunits.running = 1;
    readEventLine(eventNewunits.text, 3, eventNewunits.mod, eventNewunits.file, eventNewunits.base);
    eventNewunits.running = 0;
    G32(RVA_MOD_LINE) = line;
}

static int newunitsRunsBefore(const char *line) { return eventNewunits.waiting && !eventWordIs(line, "addstring"); }

static void eventStringsBeforeLine(const char *line, int level) {
    if (newunitsRunsBefore(line)) runWaitingNewunits(level);
}

static int newunitsTextCount(const char *args) {
    int count = 0;
    skipSpaces(&args);
    const char *close = *args == '"' ? strchr(args + 1, '"') : NULL;
    args = close ? close + 1 : args + strcspn(args, " \t\"");
    for (;;) {
        skipSpaces(&args);
        close = *args == '"' ? strchr(args + 1, '"') : NULL;
        if (!close) return count;
        count++, args = close + 1;
    }
}

static size_t addstringTextLength(const char *args) {
    const char *close = *args == '"' ? strchr(args + 1, '"') : NULL;
    return close && close > args + 1 && isLineEnd(close + 1) ? (size_t)(close + 1 - args) : 0;
}

static void refuseEventStringLine(const char *word, const char *line, const char *mod, const char *reason) {
    refuseC5mLine(word, mod[0] ? mod : "-", reason, "line=%d max=%d text=%.120s", G32(RVA_MOD_LINE), EVENT_OPTIONS_MAX, line);
}

static int eventStringsLine(const char *line, int level, const char *mod, const char *file, const char *base) {
    int adds = eventWordIs(line, "addstring"), makes = eventWordIs(line, "newunits");
    if (!adds) eventStringsBeforeLine(line, level), eventNewunits.open = 0;
    if ((!adds && !makes) || !G32(RVA_EVENT_STATE)) return 0;
    if (level != 2 && level != 3) return adds;
    const char *args = line + strcspn(line, " \t");
    skipSpaces(&args);
    if (makes) {
        eventNewunits.count = 0;
        if (newunitsTextCount(args) > 1) return refuseEventStringLine("newunits", line, mod, "use_addstring"), 1;
        eventNewunits.open = 1;
        if (level == 2 || !eventOptionTextHooked) return 0;
        eventNewunits.used = 0;
        if (keepNewunitsText(line, strlen(line)) < 0) return refuseEventStringLine("newunits", line, mod, "out_of_memory"), 0;
        snprintf(eventNewunits.mod, sizeof eventNewunits.mod, "%s", mod);
        eventNewunits.waiting = 1, eventNewunits.line = G32(RVA_MOD_LINE), eventNewunits.file = file, eventNewunits.base = base;
        return 1;
    }
    size_t length = addstringTextLength(args);
    const char *reason = !eventNewunits.open ? "no_newunits" : !length ? "bad_value" : !eventOptionTextHooked ? "site_unavailable"
                       : eventNewunits.count >= EVENT_OPTIONS_MAX - 1 ? "too_many_options" : NULL;
    if (!reason && eventNewunits.waiting && (eventNewunits.strings[eventNewunits.count] = keepNewunitsText(args, length)) < 0) reason = "out_of_memory";
    if (reason) refuseEventStringLine("addstring", line, mod, reason);
    else eventNewunits.count++;
    return 1;
}

static int eventNewunitsTextHook(const char *line, int n, char *buf, int size) {
    int count = eventNewunits.running ? eventNewunits.count + 1 : 1, k = count > 1 ? eventOptionRandom(count) : 0;
    if (k > 0 && k < count) return eventOptionTextArg(eventNewunits.text + eventNewunits.strings[k - 1], 0, buf, size);
    return eventOptionTextArg(line, n, buf, size);
}

// ---- alterterrain's numbers ------------------------------------------------------------------------
static const char *eventNumberEnd(const char *p) {
    const char *q = p + (*p == '-');
    if (*q < '0' || *q > '9') return NULL;
    while (*q >= '0' && *q <= '9') q++;
    return *q == ' ' || *q == '\t' || *q == '\r' || *q == '\n' || !*q ? q : NULL;
}

static int alterterrainCountAt(const char *args, int *all) {
    const char *p = args + strspn(args, " \t");
    size_t len = strcspn(p, " \t");
    if (spellWordIs(p, len, "alterterrain")) p += len;
    *all = 0;
    for (;;) {
        p += strspn(p, " \t");
        const char *end = eventNumberEnd(p);
        if (!end) break;
        (*all)++;
        p = end;
    }
    return *all < EVENT_OPTIONS_MAX ? *all : EVENT_OPTIONS_MAX;
}

static void checkEventOptionsLine(const char *line, int level, const char *mod) {
    if (level != 3 || G32(RVA_EVENT_STATE) < 1 || !eventWordIs(line, "alterterrain")) return;
    int all;
    alterterrainCountAt(line, &all);
    if (all <= EVENT_OPTIONS_MAX) return;
    refuseC5mLine("alterterrain", mod[0] ? mod : "-", "too_many_options", "options=%d max=%d line=%d", all, EVENT_OPTIONS_MAX, G32(RVA_MOD_LINE));
}

static int eventAlterterrainArgHook(const char *line, int n) {
    int all, count = alterterrainCountAt(line, &all), k = count > 1 ? eventOptionRandom(count) : n;
    return eventOptionIntArg(line, count > 1 && (k < 0 || k >= count) ? 0 : k);
}

#ifndef __APPLE__
#define EVENT_OPTIONS_STUB_SIZE 0x20
static int pointEventOptionCall(unsigned int callRva, unsigned int targetRva, void *hook, const char *name, int index) {
    static unsigned char *stubs;
    if (!stubs) {
        if (!(stubs = allocNear(gameBase + RVA_TEXT_SECTION))) {
            writeLog("hook_skipped", "site=%s reason=no_near_page", name);
            return 0;
        }
        makePagesReadExecute(stubs, 0x1000);
    }
    return redirectCall(callRva, targetRva, stubs + EVENT_OPTIONS_STUB_SIZE * index, hook, name, NULL);
}
#else
static int pointEventOptionCall(unsigned int callRva, unsigned int targetRva, void *hook, const char *name, int index) {
    (void)index;
    if (blTarget(gameBase + callRva) != gameBase + targetRva) {
        writeLog("hook_skipped", "site=%s reason=not_the_expected_call va=0x%llx", name, callRva + 0x100000000ULL);
        return 0;
    }
    unsigned char *trampoline = newTrampoline(hook);
    uint32_t word = trampoline ? blTo(gameBase + callRva, trampoline) : 0;
    if (trampoline && writeGameCode(gameBase + callRva, &word, 4)) return 1;
    writeLog("hook_skipped", "site=%s reason=%s", name, trampoline ? "code_unwritable" : "no_padding");
    return 0;
}
#endif

static void eventOptionsInit(void) {
    eventOptionTextArg = GAME_FN(EventTextArgFn, RVA_EVENT_TEXT_ARG);
    eventOptionIntArg = GAME_FN(EventIntArgFn, RVA_EVENT_INT_ARG);
    if (!gameBuild) {
        writeLogError("event_options_installed", "ok=0 of 2 reason=unknown_game_build");
        return;
    }
    eventOptionTextHooked = pointEventOptionCall(RVA_EVENT_NEWUNITS_TEXT_CALL, RVA_EVENT_TEXT_ARG, (void *)eventNewunitsTextHook, "event_newunits_text", 0);
    int ok = eventOptionTextHooked +
             pointEventOptionCall(RVA_EVENT_ALTERTERRAIN_ARG_CALL, RVA_EVENT_INT_ARG, (void *)eventAlterterrainArgHook, "event_alterterrain_arg", 1);
    writeInstallLog("event_options_installed", ok, 2);
}
