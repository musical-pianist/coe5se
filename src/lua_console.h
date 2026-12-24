// ---- The CoE5SE Console ---------------------------------------------------------------------------------
#pragma once

#define CONSOLE_SETTING          "console"
#define CONSOLE_KEY_SETTING      "console_key"
#define CONSOLE_SETTING_DEFAULT  1
#define CONSOLE_KEY_DEFAULT      '`'
#define CONSOLE_INPUT_MAX        65536
#define CONSOLE_HISTORY_MAX      500
#define CONSOLE_HISTORY_SAVED    (1 << 20)
#define CONSOLE_HISTORY_FILE     "console_history.txt"
#define CONSOLE_ROWS_MAX         2000
#define CONSOLE_ROW_BYTES        2000
#define CONSOLE_ECHO_LEVELS      10
#define CONSOLE_ECHO_ROWS        (CONSOLE_ROWS_MAX / 2)
#define CONSOLE_PATH_BYTES       80
#define CONSOLE_COMPLETIONS_MAX  500
#define CONSOLE_COMPLETIONS_SHOWN 40
#define CONSOLE_INPUT_ROWS       6
#define CONSOLE_ERROR_ROWS       12
#define CONSOLE_PROBLEMS_BACK    8
#define CONSOLE_BLINK_MS         500
#define CONSOLE_DRAG_MS          50
#define CONSOLE_UNDO_MAX         100
#define CONSOLE_SELECT_ALPHA     0.3f
#define CONSOLE_PIECES_MAX       128
#define CONSOLE_BAND_SHARE       0.4f
#define CONSOLE_BAND_ALPHA       0.9f
#define CONSOLE_TEXT_SIZE        16.0f
#define CONSOLE_ROW_HEIGHT       15.0f
#define CONSOLE_PAD              8.0f
#define CONSOLE_STRIP_HEIGHT     (CONSOLE_ROW_HEIGHT + CONSOLE_PAD)
#define CONSOLE_STRIP_GAP        (2 * CONSOLE_PAD)
#define CONSOLE_DRAW_BYTES       480
#define CONSOLE_PROMPT           "Console> "
#define CONSOLE_PROMPT_CUT       "...> "
#define CONSOLE_RECORD_NAME_BYTES 80
#define CONSOLE_PROMPT_BYTES     (MOD_NAME_MAX + 2 * CONSOLE_RECORD_NAME_BYTES + 8)
#define CONSOLE_TAB_SPACES       4
#define CONSOLE_GUI_SCAN_MAX     4096

#define SDL_SCANCODE_GRAVE     53
#define SDL_MOUSE_MOTION       0x400
#define SDL_MOUSE_BUTTON_DOWN  0x401
#define SDL_MOUSE_BUTTON_UP    0x402
#define SDL_MOUSE_WHEEL        0x403
#define SDL_EVENT_WHEEL_Y      20
#define SDL_EVENT_BUTTON       16
#define SDL_EVENT_CLICKS       18
#define SDL_SCANCODE_LSHIFT    225
#define SDL_SCANCODE_RSHIFT    229
#define SDL_EVENT_MOUSE_X      20
#define SDL_EVENT_MOUSE_Y      24
#define SDL_KMOD_SHIFT         0x3
#define SDLK_DELETE_KEY        0x7f
#define SDLK_NAMED_KEYS        0x40000000
#define SDLK_RIGHT_KEY         0x4000004f
#define SDLK_LEFT_KEY          0x40000050
#define SDLK_DOWN_KEY          0x40000051
#define SDLK_UP_KEY            0x40000052
#define SDLK_HOME_KEY          0x4000004a
#define SDLK_PAGEUP_KEY        0x4000004b
#define SDLK_END_KEY           0x4000004d
#define SDLK_PAGEDOWN_KEY      0x4000004e
#define SDLK_KP_DIVIDE         0x40000054
#define SDLK_KP_PERIOD         0x40000063
#define SDLK_KP_EQUALS         0x40000067
#define SDLK_KP_COMMA          0x40000085

enum { CONSOLE_INK_INPUT, CONSOLE_INK_OUTPUT, CONSOLE_INK_ERROR, CONSOLE_INK_NOTE, CONSOLE_INK_PROBLEM, CONSOLE_INK_KINDS };

typedef struct {
    char *text;
    unsigned char ink;
    unsigned repeat;
    size_t names;
    int height;
    float width;
} ConsoleRow;

typedef struct {
    char text[CONSOLE_INPUT_MAX + 1];
    size_t length, cursor;
    int marked;
    size_t anchor;
} ConsoleInput;

typedef struct {
    long long row;
    size_t at;
} ConsolePlace;

typedef struct {
    char *text;
    size_t cursor;
    int historyAt;
} ConsoleStep;
typedef struct {
    ConsoleStep steps[CONSOLE_UNDO_MAX];
    int count;
} ConsoleSteps;

enum { CONSOLE_EDIT_NONE, CONSOLE_EDIT_TYPED, CONSOLE_EDIT_ERASED, CONSOLE_EDIT_WHOLE };

enum { CONSOLE_DRAG_NONE, CONSOLE_DRAG_INPUT, CONSOLE_DRAG_OUTPUT };

static struct {
    int open;
    int running;
    int swallowText;
    int toggleScan;
    int lastScan;
    int priorTextInput;
    int presses;
    int drag;
    int dragUnit;
    ConsolePlace dragFrom, dragTo;
    int pointerX, pointerY, pointerMoved;
    unsigned long long dragScrolled;
    int inputHeld;
    size_t inputTop;
    float inputHeldWidth;
    ConsolePlace selectFrom, selectTo;
    int scroll;
    int scrollPart;
    int historyLoaded;
    int historyAt;
    int historyCount;
    int rowFirst, rowCount;
    long long rowsDropped;
    unsigned long long blinkFrom;
    char *history[CONSOLE_HISTORY_MAX];
    char *draft;
    char *pending;
    LuaScript *pendingTarget;
    LuaScript *script;
    LuaScript *target;
    unsigned char held[SDL_SCANCODE_COUNT];
    ConsoleRow rows[CONSOLE_ROWS_MAX];
    ConsoleInput input;
    ConsoleSteps undo, redo;
    int editKind;
    size_t editCursor;
} console;

// ---- Text helpers ---------------------------------------------------------------------------------------
static size_t consolePrevChar(const char *text, size_t at) {
    if (!at) return 0;
    size_t from = at;
    do at--; while (at && from - at < 4 && ((unsigned char)text[at] & 0xc0) == 0x80);
    return ((unsigned char)text[at] & 0xc0) == 0x80 ? from - 1 : at;
}

static size_t consoleNextChar(const char *text, size_t length, size_t at) {
    if (at >= length) return length;
    size_t from = at;
    do at++; while (at < length && at - from < 4 && ((unsigned char)text[at] & 0xc0) == 0x80);
    return at;
}

static int consoleWordByte(unsigned char c) { return isalnum(c) || c == '_' || c >= 0x80; }

static size_t consoleWordStart(const char *text, size_t at) {
    while (at && !consoleWordByte((unsigned char)text[at - 1])) at--;
    while (at && consoleWordByte((unsigned char)text[at - 1])) at--;
    return at;
}

static size_t consoleWordEnd(const char *text, size_t length, size_t at) {
    while (at < length && !consoleWordByte((unsigned char)text[at])) at++;
    while (at < length && consoleWordByte((unsigned char)text[at])) at++;
    return at;
}

static int consoleInsert(ConsoleInput *in, const char *text, size_t n) {
    if (in->length + n > CONSOLE_INPUT_MAX) return 0;
    memmove(in->text + in->cursor + n, in->text + in->cursor, in->length - in->cursor + 1);
    memcpy(in->text + in->cursor, text, n);
    in->length += n;
    in->cursor += n;
    in->marked = 0;
    return 1;
}

static void consoleErase(ConsoleInput *in, size_t from, size_t to) {
    if (to > in->length) to = in->length;
    if (from >= to) return;
    memmove(in->text + from, in->text + to, in->length - to + 1);
    in->length -= to - from;
    in->cursor = from;
    in->marked = 0;
}

static void consoleSetInput(ConsoleInput *in, const char *text) {
    size_t n = strlen(text);
    if (n > CONSOLE_INPUT_MAX) n = consolePrevChar(text, CONSOLE_INPUT_MAX + 1);
    memcpy(in->text, text, n);
    in->text[n] = 0;
    in->length = in->cursor = n;
    in->marked = 0;
}

static int consoleInputSelection(const ConsoleInput *in, size_t *from, size_t *to) {
    if (!in->marked || in->anchor == in->cursor) return 0;
    *from = in->anchor < in->cursor ? in->anchor : in->cursor;
    *to = in->anchor < in->cursor ? in->cursor : in->anchor;
    return 1;
}

static int consoleBlank(const char *line) {
    for (; *line; line++)
        if (!isspace((unsigned char)*line)) return 0;
    return 1;
}

static unsigned long long terrainDumpNowMs(void);

// ---- Output rows ----------------------------------------------------------------------------------------
static ConsoleRow *consoleRow(int i) { return &console.rows[(console.rowFirst + i) % CONSOLE_ROWS_MAX]; }

static void consoleSpaceTabs(char *text, size_t n) {
    for (size_t i = 0; i < n; i++)
        if (text[i] == '\t') text[i] = ' ';
}

static float consoleTextWidth(void) { return (float)G32(RVA_SCREEN_W) - 2 * CONSOLE_PAD; }

static const char *consoleRowText(const ConsoleRow *row, char *out, size_t size) {
    if (row->repeat < 2) return row->text;
    snprintf(out, size, "%s (x%u)", row->text, row->repeat);
    return out;
}

static size_t consoleRowFit(const char *text, size_t length, double width);

static int consoleRowHeight(ConsoleRow *row, float width) {
    if (row->height && row->width == width) return row->height;
    char shown[CONSOLE_ROW_BYTES + 32];
    const char *text = consoleRowText(row, shown, sizeof shown);
    size_t length = strlen(text), at = 0;
    int rows = 0;
    do at += consoleRowFit(text + at, length - at, width), rows++; while (at < length);
    row->height = rows, row->width = width;
    return rows;
}

static ConsoleRow *findConsoleProblem(const char *text, size_t names) {
    int problems = 0;
    for (int i = console.rowCount - 1; i >= 0 && problems < CONSOLE_PROBLEMS_BACK; i--) {
        ConsoleRow *row = consoleRow(i);
        if (row->ink == CONSOLE_INK_INPUT) return NULL;
        if (row->ink != CONSOLE_INK_PROBLEM) continue;
        problems++;
        if (row->names == names && !strncmp(row->text, text, names)) return row;
    }
    return NULL;
}

static void addConsoleRowPart(int ink, const char *text, size_t n, size_t more, size_t names) {
    if (!names) names = n;
    ConsoleRow *same = ink == CONSOLE_INK_PROBLEM ? findConsoleProblem(text, names) : NULL;
    if (same) {
        if (same->repeat < UINT_MAX) same->repeat++;
        same->height = 0;
    }
    size_t keep = n > CONSOLE_ROW_BYTES ? consolePrevChar(text, CONSOLE_ROW_BYTES + 1) : n, size = 0, k = 0;
    more += n - keep;
    for (size_t i = 0; i < keep; i++) size += text[i] == '\t' ? CONSOLE_TAB_SPACES : text[i] ? 1 : strlen("\\000");
    char tail[48] = "";
    if (more) snprintf(tail, sizeof tail, " ... (%zu more bytes)", more);
    char *copy = malloc(size + strlen(tail) + 1);
    if (!copy) return;
    for (size_t i = 0; i < keep; i++) {
        if (text[i] == '\t') for (int t = 0; t < CONSOLE_TAB_SPACES; t++) copy[k++] = ' ';
        else if (text[i]) copy[k++] = text[i];
        else memcpy(copy + k, "\\000", 4), k += 4;
    }
    memcpy(copy + k, tail, strlen(tail) + 1);
    if (same) {
        free(same->text);
        same->text = copy;
        return;
    }
    if (console.rowCount == CONSOLE_ROWS_MAX) {
        free(console.rows[console.rowFirst].text);
        console.rowFirst = (console.rowFirst + 1) % CONSOLE_ROWS_MAX;
        console.rowCount--;
        console.rowsDropped++;
    }
    ConsoleRow *row = consoleRow(console.rowCount++);
    row->text = copy;
    row->ink = (unsigned char)ink;
    row->repeat = 1;
    row->names = names;
    row->height = 0;
    if (!console.scroll && !console.scrollPart) return;
    if (console.scroll < console.rowCount - 1) console.scroll++;
    else console.scrollPart = consoleRowHeight(consoleRow(0), consoleTextWidth()) - 1;
}

static void addConsoleText(int ink, const char *text, size_t length, size_t more) {
    for (;;) {
        const char *end = memchr(text, '\n', length);
        size_t line = end ? (size_t)(end - text) : length, n = line;
        if (n && text[n - 1] == '\r') n--;
        addConsoleRowPart(ink, text, n, end ? 0 : more, 0);
        if (!end) return;
        text += line + 1;
        length -= line + 1;
    }
}

static void addConsoleRows(int ink, const char *text) { addConsoleText(ink, text, strlen(text), 0); }

static PRINTF_FORMAT(2, 3) void addConsoleRowf(int ink, const char *fmt, ...) {
    char text[CONSOLE_ROW_BYTES + 1];
    va_list ap;
    va_start(ap, fmt);
    int whole = vsnprintf(text, sizeof text, fmt, ap);
    va_end(ap);
    endAtWholeLetter(text, sizeof text);
    size_t n = strlen(text);
    addConsoleText(ink, text, n, whole > (int)n ? (size_t)whole - n : 0);
}

typedef struct {
    char text[CONSOLE_ROW_BYTES + 1];
    size_t n, more;
} ConsoleText;

static void appendConsoleText(ConsoleText *out, const char *text, size_t n) {
    size_t room = out->more ? 0 : sizeof out->text - 1 - out->n;
    size_t keep = n <= room ? n : room ? consolePrevChar(text, room + 1) : 0;
    memcpy(out->text + out->n, text, keep);
    out->n += keep;
    out->text[out->n] = 0;
    out->more += n - keep;
}
static void appendConsoleString(ConsoleText *out, const char *text) { appendConsoleText(out, text, strlen(text)); }

static void appendConsoleCount(ConsoleText *out, long long count) {
    char text[32];
    snprintf(text, sizeof text, "...+%lld", count);
    appendConsoleString(out, text);
}

static void appendConsoleCut(ConsoleText *out, const char *text, size_t n, size_t most) {
    size_t keep = n <= most ? n : consolePrevChar(text, most + 1);
    appendConsoleText(out, text, keep);
    if (keep < n) appendConsoleCount(out, (long long)(n - keep));
}

static void clearConsoleRows(void) {
    for (int i = 0; i < console.rowCount; i++) {
        free(consoleRow(i)->text);
        consoleRow(i)->text = NULL;
    }
    console.rowFirst = console.rowCount = console.scroll = console.scrollPart = 0;
    console.rowsDropped = 0;
    console.selectTo = console.selectFrom;
    if (console.drag == CONSOLE_DRAG_OUTPUT) console.drag = CONSOLE_DRAG_NONE;
}

static int consoleOn(void) {
    const ModSetting *set = findDeclaredSetting(COE5SE_MOD, CONSOLE_SETTING);
    return set ? settingValueNow(set) != 0 : CONSOLE_SETTING_DEFAULT;
}

static int consoleKeyValue(void) {
    const ModSetting *set = findDeclaredSetting(COE5SE_MOD, CONSOLE_KEY_SETTING);
    return set ? settingValueNow(set) : CONSOLE_KEY_DEFAULT;
}

static const char *consoleScriptLabel(const char *mod) { return !strcmp(mod, CONSOLE_SCRIPT_NAME) ? "Console" : mod; }

static int isNotingConsoleRefusals(void);
static void noteConsoleRefusal(const char *mod, const char *call, const char *reason, const char *detail) {
    if (!consoleOn() || isNotingConsoleRefusals()) return;
    char text[CONSOLE_ROW_BYTES + 1];
    snprintf(text, sizeof text, "%s: %s refused (%s)", consoleScriptLabel(mod), call, reason);
    size_t names = strlen(text);
    snprintf(text + names, sizeof text - names, "%s%s", detail[0] ? " " : "", detail);
    addConsoleRowPart(CONSOLE_INK_PROBLEM, text, strlen(text), 0, names);
}

static void noteConsoleError(const char *mod, const char *error) {
    if (!consoleOn()) return;
    addConsoleRowf(CONSOLE_INK_ERROR, "%s: script stopped: %s", consoleScriptLabel(mod), error);
}

static int consoleShowsPrints(const LuaScript *s) { return consoleLineRuns(s) || (s && s == console.script && consoleOn()); }

static void consoleCaptureText(const LuaScript *s, const char *text, size_t length) {
    if (consoleShowsPrints(s)) addConsoleText(CONSOLE_INK_OUTPUT, text, length, 0);
}

static void consoleCaptureWarning(const LuaScript *s, const char *text) {
    static const char LABEL[] = "Lua warning: ";
    if (!consoleShowsPrints(s)) return;
    size_t n = strlen(text);
    char *shown = malloc(sizeof LABEL + n);
    if (!shown) return;
    memcpy(shown, LABEL, sizeof LABEL - 1);
    memcpy(shown + sizeof LABEL - 1, text, n + 1);
    addConsoleRows(CONSOLE_INK_OUTPUT, shown);
    free(shown);
}

// ---- Editing the typed line ----------------------------------------------------------------------------
static void touchConsoleInput(void) {
    console.drag = CONSOLE_DRAG_NONE;
    console.selectTo = console.selectFrom;
    console.inputHeld = 0;
}

static void moveConsoleCursor(size_t to, int extend) {
    ConsoleInput *in = &console.input;
    touchConsoleInput();
    if (extend && !in->marked) in->anchor = in->cursor;
    in->marked = extend;
    in->cursor = to;
}

static int pushConsoleStep(ConsoleSteps *steps) {
    char *text = strdup(console.input.text);
    if (!text) return 0;
    if (steps->count == CONSOLE_UNDO_MAX) {
        free(steps->steps[0].text);
        memmove(steps->steps, steps->steps + 1, sizeof steps->steps[0] * --steps->count);
    }
    steps->steps[steps->count++] = (ConsoleStep){text, console.input.cursor, console.historyAt};
    return 1;
}

static void emptyConsoleSteps(ConsoleSteps *steps) {
    while (steps->count) free(steps->steps[--steps->count].text);
}

static void takeConsoleStep(ConsoleSteps *from, ConsoleSteps *to) {
    if (!from->count || !pushConsoleStep(to)) return;
    ConsoleStep step = from->steps[--from->count];
    touchConsoleInput();
    consoleSetInput(&console.input, step.text);
    console.input.cursor = step.cursor;
    console.historyAt = step.historyAt;
    console.editKind = CONSOLE_EDIT_NONE;
    free(step.text);
}

static void startConsoleEdit(int kind, int selected) {
    touchConsoleInput();
    if (kind != CONSOLE_EDIT_WHOLE && kind == console.editKind && !selected && console.input.cursor == console.editCursor) return;
    pushConsoleStep(&console.undo);
    emptyConsoleSteps(&console.redo);
    console.editKind = kind;
}

static int editConsoleInput(int kind, size_t from, size_t to, const char *text, size_t n) {
    ConsoleInput *in = &console.input;
    int selected = consoleInputSelection(in, &from, &to);
    if (from == to && !n) return 1;
    if (in->length - (to - from) + n > CONSOLE_INPUT_MAX) return 0;
    startConsoleEdit(kind, selected);
    consoleErase(in, from, to);
    in->cursor = from;
    consoleInsert(in, text, n);
    console.editCursor = in->cursor;
    return 1;
}

// ---- History --------------------------------------------------------------------------------------------
static void writeConsoleHistoryLine(FILE *f, const char *line) {
    for (const char *c = line; *c; c++) {
        if (*c == '\\') fputs("\\\\", f);
        else if (*c == '\n') fputs("\\n", f);
        else if (*c == '\r') fputs("\\r", f);
        else fputc(*c, f);
    }
    fputc('\n', f);
}

static void readConsoleHistoryLine(char *line) {
    char *out = line;
    for (const char *c = line; *c; c++) {
        if (*c == '\\' && c[1] == 'n') *out++ = '\n', c++;
        else if (*c == '\\' && c[1] == 'r') *out++ = '\r', c++;
        else if (*c == '\\' && c[1] == '\\') *out++ = '\\', c++;
        else *out++ = *c;
    }
    *out = 0;
}

static void addConsoleHistory(const char *line) {
    if (consoleBlank(line)) return;
    if (console.historyCount && !strcmp(console.history[console.historyCount - 1], line)) return;
    char *copy = strdup(line);
    if (!copy) return;
    if (console.historyCount == CONSOLE_HISTORY_MAX) {
        free(console.history[0]);
        console.historyCount--;
        memmove(console.history, console.history + 1, sizeof console.history[0] * (size_t)console.historyCount);
    }
    console.history[console.historyCount++] = copy;
}

static void loadConsoleHistory(void) {
    if (console.historyLoaded) return;
    console.historyLoaded = 1;
    char path[MAX_PATH];
    if (!coe5seUserFile(CONSOLE_HISTORY_FILE, path, sizeof path)) return;
    FILE *f = fopen(path, "rb");
    if (!f) return;
    int size = 2 * CONSOLE_INPUT_MAX + 2;
    char *line = malloc((size_t)size);
    while (line && fgets(line, size, f)) {
        line[strcspn(line, "\r\n")] = 0;
        readConsoleHistoryLine(line);
        addConsoleHistory(line);
    }
    free(line);
    fclose(f);
    writeLog("console_history_read", "lines=%d", console.historyCount);
}

static void saveConsoleHistory(void) {
    char path[MAX_PATH], fresh[MAX_PATH];
    if (!coe5seUserFile(CONSOLE_HISTORY_FILE, path, sizeof path) || !buildPath(fresh, sizeof fresh, __func__, "%s.new", path)) return;
    FILE *f = fopen(fresh, "wb");
    if (!f) {
        writeLogWarning("console_history_not_written", "reason=open_failed");
        return;
    }
    int first = console.historyCount;
    for (size_t bytes = 0; first && (bytes += strlen(console.history[first - 1]) + 1) <= CONSOLE_HISTORY_SAVED;) first--;
    for (int i = first; i < console.historyCount; i++) writeConsoleHistoryLine(f, console.history[i]);
    int ok = !ferror(f);
    if (fclose(f)) ok = 0;
#ifdef _WIN32
    ok = ok && MoveFileExA(fresh, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
#else
    ok = ok && !rename(fresh, path);
#endif
    if (ok) return;
    remove(fresh);
    writeLogWarning("console_history_not_written", "reason=write_failed");
}

static void showConsoleHistory(int at) {
    if (at < 0 || at > console.historyCount || at == console.historyAt) return;
    if (console.historyAt == console.historyCount) {
        free(console.draft);
        console.draft = strdup(console.input.text);
    }
    startConsoleEdit(CONSOLE_EDIT_WHOLE, 0);
    console.historyAt = at;
    consoleSetInput(&console.input, at == console.historyCount ? (console.draft ? console.draft : "") : console.history[at]);
}

// ---- The key ---------------------------------------------------------------------------------------------
static int consoleKeyOpens(int value, int scan, int code, int sym, unsigned mod) {
    if (value == KEY_NONE) return 0;
    int ctrl = (mod & SDL_KMOD_CTRL) != 0, alt = (mod & SDL_KMOD_ALT) != 0, gui = (mod & SDL_KMOD_GUI) != 0;
    int base = keyBase(value), modifier = keyModifier(value);
    if (value == CONSOLE_KEY_DEFAULT) return scan == SDL_SCANCODE_GRAVE && !ctrl && !alt && !gui;
    if (gui) return 0;
    int wantCtrl = modifier == KEY_CTRL || modifier == KEY_CTRL_SHIFT, wantAlt = modifier == KEY_ALT;
    if (ctrl != wantCtrl || alt != wantAlt) return 0;
    if (keyNamedName(base)) return code == base;
    if (!modifier) return 0;
    if (modifier == KEY_CTRL_SHIFT && !(mod & SDL_KMOD_SHIFT)) return 0;
    return sym == base;
}

static int consoleTextOpens(int value, const char *text) {
    if (value == KEY_NONE || value == CONSOLE_KEY_DEFAULT || keyModifier(value) || keyNamedName(value)) return 0;
    return value > ' ' && value < 127 && text[0] == (char)value && !text[1];
}

static int gameTextFieldShown(void) {
    const unsigned char *table = GAME_PTR(RVA_GUI_TABLE);
    int last = G32(RVA_GUI_LAST_SLOT);
    for (int i = 0; i <= last && i < CONSOLE_GUI_SCAN_MAX; i++) {
        short kind;
        memcpy(&kind, table + (size_t)i * GUI_STRIDE + GUI_ELEMENT_KIND, sizeof kind);
        if (kind == GUI_KIND_TEXT_FIELD) return 1;
    }
    return 0;
}

static int consoleMayOpen(void) {
    return consoleOn() && netRoleNow() != NET_ROLE_OFFICIAL && findSdlTextInput();
}

static void openConsole(void) {
    loadConsoleHistory();
    console.open = 1;
    console.blinkFrom = terrainDumpNowMs();
    console.historyAt = console.historyCount;
    console.priorTextInput = testFieldText.active() != 0;
    testFieldText.start();
    memset(keysHeld, 0, sizeof keysHeld);
    memset(keyStateWritten, 0, sizeof keyStateWritten);
    memset(GAME_PTR(RVA_KEY_STATE), 0, KEY_STATE_SIZE);
    writeLog("console_opened", "state=%s", console.target ? console.target->mod : CONSOLE_SCRIPT_NAME);
}

static int consoleInAiTurn(void);
static void closeConsole(void) {
    if (!console.open) return;
    console.open = 0;
    if (console.pending && (consoleInAiTurn() || !consoleOn() || netRoleNow() == NET_ROLE_OFFICIAL)) {
        writeLog("console_line_withdrawn", "reason=console_closed");
        free(console.pending);
        console.pending = NULL;
    }
    if (testFieldText.active && testFieldText.start && testFieldText.stop) {
        int active = testFieldText.active() != 0;
        if (console.priorTextInput && !active) testFieldText.start();
        else if (!console.priorTextInput && active) testFieldText.stop();
    }
    console.drag = CONSOLE_DRAG_NONE;
    writeLog("console_closed", "lines=%d", console.historyCount);
}

// ---- The band's place ------------------------------------------------------------------------------------
static float consoleBandHeight(void) { return (float)G32(RVA_SCREEN_H) * CONSOLE_BAND_SHARE; }

static int consoleBandHolds(int y) {
    int windowH = G32(RVA_WINDOW_H), sdlH = G32(RVA_SDL_WINDOW_H);
    if (windowH <= 0) return 0;
    float drawn = sdlH > 0 ? (float)y * (float)windowH / (float)sdlH : (float)y;
    return drawn >= (float)windowH * (1.0f - CONSOLE_BAND_SHARE);
}

static int consoleRowsShown(void) {
    int rows = (int)((consoleBandHeight() - 2 * CONSOLE_PAD) / CONSOLE_ROW_HEIGHT) - 2;
    return rows > 1 ? rows : 1;
}

static void scrollConsole(int rows) {
    float width = consoleTextWidth();
    while (rows && console.rowCount) {
        int last = consoleRowHeight(consoleRow(console.rowCount - 1 - console.scroll), width) - 1;
        if (console.scrollPart > last) console.scrollPart = last;
        int left = rows > 0 ? last - console.scrollPart : console.scrollPart, step = rows > 0 ? 1 : -1;
        if (abs(rows) <= left) {
            console.scrollPart += rows;
            return;
        }
        if (console.scroll == (rows > 0 ? console.rowCount - 1 : 0)) {
            console.scrollPart = rows > 0 ? last : 0;
            return;
        }
        rows -= step * (left + 1);
        console.scroll += step;
        console.scrollPart = step > 0 ? 0 : consoleRowHeight(consoleRow(console.rowCount - 1 - console.scroll), width) - 1;
    }
}

static void printConsoleHistory(int count) {
    int first = console.historyCount, found = 0;
    while (first && found < count) found += console.history[--first][0] != '/';
    if (!found) addConsoleRows(CONSOLE_INK_NOTE, "No lines yet");
    for (int i = first; i < console.historyCount; i++)
        if (console.history[i][0] != '/') addConsoleRows(CONSOLE_INK_OUTPUT, console.history[i]);
}

// ---- Tab completion ----------------------------------------------------------------------------------------
static void runConsoleCall(LuaScript *s, lua_CFunction run, void *context, int showError);

typedef struct {
    const char *chain;
    size_t chainLength;
    char *names[CONSOLE_COMPLETIONS_MAX];
    int count;
    long long more;
} ConsoleCompletion;

static void keepConsoleCompletion(ConsoleCompletion *c, const char *name, size_t n) {
    for (int i = 0; i < c->count; i++)
        if (strlen(c->names[i]) == n && !memcmp(c->names[i], name, n)) return;
    char *copy = c->count < CONSOLE_COMPLETIONS_MAX ? malloc(n + 1) : NULL;
    if (!copy) {
        c->more++;
        return;
    }
    memcpy(copy, name, n);
    copy[n] = 0;
    c->names[c->count++] = copy;
}

static void listConsoleCompletions(const ConsoleCompletion *c) {
    ConsoleText list = {.n = 0};
    int i = 0;
    for (; i < c->count && i < CONSOLE_COMPLETIONS_SHOWN; i++) {
        if (i && list.n + strlen(c->names[i]) + 32 > CONSOLE_ROW_BYTES) break;
        if (i) appendConsoleString(&list, "  ");
        appendConsoleString(&list, c->names[i]);
    }
    if (i < c->count || c->more) {
        if (i) appendConsoleString(&list, "  ");
        appendConsoleCount(&list, c->count - i + c->more);
    }
    addConsoleText(CONSOLE_INK_NOTE, list.text, list.n, list.more);
}
static void dropConsoleCompletions(ConsoleCompletion *c) {
    for (int i = 0; i < c->count; i++) free(c->names[i]);
    c->count = 0, c->more = 0;
}
static int completeConsoleCommandName(size_t end, size_t to);
static void gatherConsoleCommandWords(ConsoleCompletion *c, const char *line, size_t cursor);

static int compareConsoleNames(const void *a, const void *b) { return strcmp(*(char *const *)a, *(char *const *)b); }

static int consoleLuaName(const char *name, size_t n) {
    if (!n || isdigit((unsigned char)name[0])) return 0;
    for (size_t i = 0; i < n; i++)
        if (!isalnum((unsigned char)name[i]) && name[i] != '_') return 0;
    return 1;
}

static int gatherConsoleNames(lua_State *L) {
    ConsoleCompletion *c = lua_touserdata(L, 1);
    lua_settop(L, 0);
    lua_pushglobaltable(L);
    const char *part = c->chain, *end = c->chain + c->chainLength;
    for (;;) {
        const char *dot = part;
        while (dot < end && *dot != '.' && *dot != ':') dot++;
        if (dot == end) break;
        lua_pushlstring(L, part, (size_t)(dot - part));
        if (lua_rawget(L, -2) != LUA_TTABLE) return 0;
        lua_remove(L, -2);
        part = dot + 1;
    }
    size_t prefix = (size_t)(end - part);
    lua_pushnil(L);
    while (lua_next(L, -2)) {
        lua_pop(L, 1);
        size_t n = 0;
        const char *name = lua_type(L, -1) == LUA_TSTRING ? lua_tolstring(L, -1, &n) : NULL;
        if (n < prefix || (prefix && memcmp(name, part, prefix))) continue;
        if (name && consoleLuaName(name, n)) keepConsoleCompletion(c, name, n);
        else c->more++;
    }
    return 0;
}

static void completeConsoleName(LuaScript *s) {
    ConsoleInput *in = &console.input;
    size_t end = in->cursor, selectedTo;
    consoleInputSelection(in, &end, &selectedTo);
    if (completeConsoleCommandName(end, in->marked && in->anchor != in->cursor ? selectedTo : end)) return;
    size_t start = end;
    while (start && (isalnum((unsigned char)in->text[start - 1]) || in->text[start - 1] == '_' || in->text[start - 1] == '.' ||
                     in->text[start - 1] == ':'))
        start--;
    if (!s || !s->L || s->stopping) return;
    ConsoleCompletion c = {.chain = in->text + start, .chainLength = end - start};
    gatherConsoleCommandWords(&c, in->text, end);
    if (start != end) runConsoleCall(s, gatherConsoleNames, &c, 0);
    if (!c.count && !c.more) return;
    qsort(c.names, (size_t)c.count, sizeof c.names[0], compareConsoleNames);
    const char *last = c.chain + c.chainLength;
    while (last > c.chain && last[-1] != '.' && last[-1] != ':') last--;
    size_t typed = (size_t)(c.chain + c.chainLength - last), shared = c.count ? strlen(c.names[0]) : 0;
    for (int i = 1; i < c.count; i++) {
        size_t k = 0;
        while (k < shared && c.names[i][k] == c.names[0][k]) k++;
        shared = k;
    }
    if (shared > typed) editConsoleInput(CONSOLE_EDIT_WHOLE, end, end, c.names[0] + typed, shared - typed);
    else if (c.count > 1 || c.more) listConsoleCompletions(&c);
    dropConsoleCompletions(&c);
}

// ---- A returned value's echo -------------------------------------------------------------------------------
static double consoleLettersWidth(const char *text, size_t length);
static void clearConsoleLetterWidths(void);

typedef struct {
    ConsoleText row;
    int rows;
    int marked;
    int parents, keys;
    int order, texts;
    int results;
    float width;
    const char *line;
    size_t lineBytes;
} ConsoleEcho;

typedef struct {
    int kind;
    int whole;
    double number;
    lua_Integer integer;
    const char *text;
    size_t length;
    int index;
} ConsoleKey;

typedef struct {
    lua_Integer list;
    lua_Integer count;
    int hides;
    int sorted, keys;
} ConsoleTable;

static int compareConsoleKeys(const void *a, const void *b) {
    const ConsoleKey *x = a, *y = b;
    if (x->kind != y->kind) return x->kind - y->kind;
    if (x->kind == 1) {
        int c = memcmp(x->text, y->text, x->length < y->length ? x->length : y->length);
        if (c) return c;
        if (x->length != y->length) return x->length < y->length ? -1 : 1;
    } else {
        if (x->number != y->number) return x->number < y->number ? -1 : 1;
        if (x->whole != y->whole) return x->whole - y->whole;
        if (x->integer != y->integer) return x->integer < y->integer ? -1 : 1;
    }
    return x->index - y->index;
}

static int consoleTableHides(lua_State *L, int t) {
    static const char *const FIELDS[] = {"__index", "__pairs"};
    for (int i = 0; i < 2; i++) {
        if (luaL_getmetafield(L, t, FIELDS[i]) == LUA_TNIL) continue;
        lua_pop(L, 1);
        return 1;
    }
    return 0;
}

static lua_Integer countConsoleEntries(lua_State *L, int t, lua_Integer most) {
    lua_Integer count = 0;
    lua_pushnil(L);
    while (lua_next(L, t)) {
        lua_pop(L, 1);
        coe5seChargeLuaSteps(L, 1);
        if (++count == most) {
            lua_pop(L, 1);
            break;
        }
    }
    return count;
}

static int openConsoleTable(lua_State *L, int t, lua_Integer most, ConsoleTable *out) {
    out->count = countConsoleEntries(L, t, most ? most + 1 : 0);
    if (most && out->count > most) return 0;
    out->hides = consoleTableHides(L, t);
    out->list = 0;
    while (lua_rawgeti(L, t, out->list + 1) != LUA_TNIL) {
        lua_pop(L, 1);
        coe5seChargeLuaSteps(L, 1);
        out->list++;
    }
    lua_pop(L, 1);
    size_t others = out->count > out->list ? (size_t)(out->count - out->list) : 0, n = 0, bytes = 0;
    if (others > INT_MAX) luaL_error(L, "not enough memory");
    ConsoleKey *sorted = lua_newuserdatauv(L, (others ? others : 1) * sizeof *sorted, 0);
    out->sorted = lua_gettop(L);
    lua_createtable(L, (int)others, 0);
    out->keys = lua_gettop(L);
    lua_pushnil(L);
    while (lua_next(L, t)) {
        lua_pop(L, 1);
        coe5seChargeLuaSteps(L, 1);
        if (lua_isinteger(L, -1) && lua_tointeger(L, -1) >= 1 && lua_tointeger(L, -1) <= out->list) continue;
        if (n == others) {
            lua_pop(L, 1);
            break;
        }
        ConsoleKey *key = &sorted[n++];
        memset(key, 0, sizeof *key);
        key->index = (int)n;
        int type = lua_type(L, -1);
        key->kind = type == LUA_TNUMBER ? 0 : type == LUA_TSTRING ? 1 : type == LUA_TBOOLEAN ? 2 : 3;
        if (type == LUA_TNUMBER) {
            key->number = lua_tonumber(L, -1);
            key->whole = lua_isinteger(L, -1);
            if (key->whole) key->integer = lua_tointeger(L, -1);
        } else if (type == LUA_TSTRING) {
            key->text = lua_tolstring(L, -1, &key->length);
            bytes += key->length;
        } else if (type == LUA_TBOOLEAN) key->number = lua_toboolean(L, -1);
        lua_pushvalue(L, -1);
        lua_rawseti(L, out->keys, (lua_Integer)n);
    }
    out->count = out->list + (lua_Integer)n;
    size_t rounds = 0;
    while (n >> rounds > 1) rounds++;
    coe5seChargeLuaSteps(L, (n + bytes / 64) * rounds);
    qsort(sorted, n, sizeof *sorted, compareConsoleKeys);
    return 1;
}

static int pushConsoleEntry(lua_State *L, int t, const ConsoleTable *table, lua_Integer i) {
    if (i < table->list) lua_pushinteger(L, i + 1);
    else lua_rawgeti(L, table->keys, ((const ConsoleKey *)lua_touserdata(L, table->sorted))[i - table->list].index);
    int key = lua_gettop(L);
    lua_pushvalue(L, key);
    lua_rawget(L, t);
    return key;
}

static void markConsoleTable(lua_State *L, ConsoleEcho *e, int t, int parent, int key) {
    lua_pushvalue(L, t);
    lua_pushvalue(L, parent ? parent : key);
    lua_rawset(L, e->parents);
    if (parent) {
        lua_pushvalue(L, t);
        lua_pushvalue(L, key);
        lua_rawset(L, e->keys);
    }
    lua_pushvalue(L, t);
    lua_rawseti(L, e->order, ++e->marked);
}

static void unmarkConsoleTables(lua_State *L, ConsoleEcho *e, int marked) {
    for (; e->marked > marked; e->marked--) {
        for (int i = 0; i < 2; i++) {
            lua_rawgeti(L, e->order, e->marked);
            lua_pushnil(L);
            lua_rawset(L, i ? e->keys : e->parents);
        }
    }
}

static int consoleTableShown(lua_State *L, const ConsoleEcho *e, int v) {
    if (lua_type(L, v) != LUA_TTABLE) return 0;
    lua_pushvalue(L, v);
    int shown = lua_rawget(L, e->parents) != LUA_TNIL;
    lua_pop(L, 1);
    return shown;
}

static int consoleHasText(lua_State *L, int v) {
    if (luaL_getmetafield(L, v, "__tostring") == LUA_TNIL) return 0;
    lua_pop(L, 1);
    return 1;
}

static const char *pushConsoleToString(lua_State *L, const ConsoleEcho *e, int v, size_t *n) {
    lua_pushvalue(L, v);
    if (lua_rawget(L, e->texts) == LUA_TSTRING) return lua_tolstring(L, -1, n);
    lua_pop(L, 1);
    const char *text = luaL_tolstring(L, v, n);
    int type = lua_type(L, v);
    if (type == LUA_TTABLE || type == LUA_TUSERDATA) {
        lua_pushvalue(L, v);
        lua_pushvalue(L, -2);
        lua_rawset(L, e->texts);
    }
    return text;
}

static void appendConsoleEscaped(ConsoleText *out, const char *text, size_t n, char quote) {
    const char quoted[2] = {quote, 0};
    size_t i = 0;
    appendConsoleString(out, quoted);
    while (i < n && !out->more) {
        unsigned char c = (unsigned char)text[i];
        uint32_t code;
        size_t letter = (size_t)fallbackReadLetter((const unsigned char *)text + i, n - i, &code);
        char esc[8] = "";
        if (quote && (c == (unsigned char)quote || c == '\\')) snprintf(esc, sizeof esc, "\\%c", c);
        else if (c == '\n') snprintf(esc, sizeof esc, "\\n");
        else if (c == '\t') snprintf(esc, sizeof esc, "\\t");
        else if (c < 0x20 || c == 0x7f) snprintf(esc, sizeof esc, "\\%03d", c);
        if (esc[0]) appendConsoleString(out, esc);
        else appendConsoleText(out, text + i, letter);
        i += letter;
    }
    out->more += n - i;
    appendConsoleString(out, quoted);
}

static void appendConsoleClosed(lua_State *L, ConsoleText *out, int t) {
    lua_Integer count = countConsoleEntries(L, t, 0);
    int hides = consoleTableHides(L, t);
    appendConsoleString(out, "{");
    if (count) appendConsoleCount(out, count);
    if (count && hides) appendConsoleString(out, ", ");
    if (hides) appendConsoleString(out, "<metatable>");
    appendConsoleString(out, "}");
}

static int consoleFieldName(const char *name, size_t n) {
    static const char *const WORDS[] = {"and", "break", "do", "else", "elseif", "end", "false", "for", "function", "goto", "if", "in",
                                        "local", "nil", "not", "or", "repeat", "return", "then", "true", "until", "while"};
    if (!consoleLuaName(name, n)) return 0;
    for (size_t i = 0; i < sizeof WORDS / sizeof WORDS[0]; i++)
        if (strlen(WORDS[i]) == n && !memcmp(WORDS[i], name, n)) return 0;
    return 1;
}

static void appendConsolePlain(lua_State *L, ConsoleEcho *e, int v, int path);

static void appendConsoleKey(lua_State *L, ConsoleEcho *e, int key, int path) {
    size_t n;
    const char *name = lua_type(L, key) == LUA_TSTRING ? lua_tolstring(L, key, &n) : NULL;
    if (name && consoleFieldName(name, n)) {
        if (path) appendConsoleString(&e->row, ".");
        appendConsoleText(&e->row, name, n);
        return;
    }
    appendConsoleString(&e->row, "[");
    appendConsolePlain(L, e, key, !path);
    appendConsoleString(&e->row, "]");
}

static void appendConsoleRoot(ConsoleEcho *e, lua_Integer value) {
    const char *line = e->line ? e->line : "...";
    size_t n = e->line ? e->lineBytes : 3;
    int names = e->line != NULL;
    for (size_t at = 0; names && at < n;) {
        const char *dot = memchr(line + at, '.', n - at);
        size_t part = dot ? (size_t)(dot - line) - at : n - at;
        names = consoleFieldName(line + at, part) && !(dot && at + part + 1 == n);
        at += part + 1;
    }
    char before[32] = "(";
    if (e->results > 1) snprintf(before, sizeof before, "(select(%lld, ", (long long)value);
    if (!names) appendConsoleString(&e->row, before);
    appendConsoleText(&e->row, line, n);
    if (!names) appendConsoleString(&e->row, e->results > 1 ? "))" : ")");
}

static void appendConsolePath(lua_State *L, ConsoleEcho *e, int t) {
    int top = lua_gettop(L);
    lua_pushvalue(L, t);
    while (lua_type(L, -1) == LUA_TTABLE) {
        lua_pushvalue(L, -1);
        lua_rawget(L, e->parents);
    }
    int at = lua_gettop(L);
    appendConsoleRoot(e, lua_tointeger(L, at));
    for (at -= 2; at > top; at--) {
        lua_pushvalue(L, at);
        lua_rawget(L, e->keys);
        appendConsoleKey(L, e, lua_gettop(L), 1);
        lua_pop(L, 1);
    }
    lua_settop(L, top);
}

static void appendConsolePlain(lua_State *L, ConsoleEcho *e, int v, int path) {
    size_t n;
    int type = lua_type(L, v), top = lua_gettop(L);
    if (type == LUA_TSTRING) {
        const char *text = lua_tolstring(L, v, &n);
        appendConsoleEscaped(&e->row, text, n, '"');
        return;
    }
    if (type == LUA_TTABLE && !consoleHasText(L, v)) {
        if (path && consoleTableShown(L, e, v)) appendConsolePath(L, e, v);
        else appendConsoleClosed(L, &e->row, v);
        return;
    }
    const char *text = pushConsoleToString(L, e, v, &n);
    appendConsoleEscaped(&e->row, text, n, 0);
    if (type == LUA_TTABLE && (consoleTableHides(L, v) || countConsoleEntries(L, v, 1))) {
        appendConsoleString(&e->row, " ");
        appendConsoleClosed(L, &e->row, v);
    }
    lua_settop(L, top);
}

static int consoleOpens(lua_State *L, const ConsoleEcho *e, int v, int level) {
    return lua_type(L, v) == LUA_TTABLE && level <= CONSOLE_ECHO_LEVELS && !consoleHasText(L, v) && !consoleTableShown(L, e, v);
}

static int consoleRowFits(const ConsoleEcho *e, size_t extra) {
    if (e->row.more || e->row.n + extra > CONSOLE_DRAW_BYTES) return 0;
    return e->width <= 0 || consoleLettersWidth(e->row.text, e->row.n) + (extra ? consoleLettersWidth(",", 1) : 0) <= e->width;
}

static int appendConsoleInline(lua_State *L, ConsoleEcho *e, int v, int level, int parent, int key) {
    if (!consoleOpens(L, e, v, level)) {
        appendConsolePlain(L, e, v, 1);
        return consoleRowFits(e, 0);
    }
    ConsoleTable table;
    int top = lua_gettop(L);
    if (!openConsoleTable(L, v, CONSOLE_DRAW_BYTES / 3, &table)) return 0;
    markConsoleTable(L, e, v, parent, key);
    appendConsoleString(&e->row, "{");
    for (lua_Integer i = 0; i < table.count; i++) {
        if (i) appendConsoleString(&e->row, ", ");
        int name = pushConsoleEntry(L, v, &table, i);
        if (i >= table.list) {
            appendConsoleKey(L, e, name, 0);
            appendConsoleString(&e->row, " = ");
        }
        if (!appendConsoleInline(L, e, name + 1, level + 1, v, name)) return 0;
        lua_settop(L, name - 1);
    }
    if (table.count && table.hides) appendConsoleString(&e->row, ", ");
    if (table.hides) appendConsoleString(&e->row, "<metatable>");
    appendConsoleString(&e->row, "}");
    lua_settop(L, top);
    return consoleRowFits(e, 0);
}

static int tryConsoleInline(lua_State *L, ConsoleEcho *e, int v, int level, int parent, int key, size_t extra) {
    size_t n = e->row.n, more = e->row.more;
    int marked = e->marked, top = lua_gettop(L);
    if (appendConsoleInline(L, e, v, level, parent, key) && consoleRowFits(e, extra)) return 1;
    e->row.n = n, e->row.more = more, e->row.text[n] = 0;
    lua_settop(L, top);
    unmarkConsoleTables(L, e, marked);
    return 0;
}

static void nextConsoleEchoRow(ConsoleEcho *e, int level) {
    addConsoleRowPart(CONSOLE_INK_OUTPUT, e->row.text, e->row.n, e->row.more, 0);
    e->rows++;
    e->row.n = e->row.more = 0;
    e->row.text[0] = 0;
    for (int i = 0; i < level; i++) appendConsoleString(&e->row, "  ");
}

static void appendConsoleRows(lua_State *L, ConsoleEcho *e, int t, int level, int parent, int key, int after) {
    ConsoleTable table;
    int top = lua_gettop(L);
    openConsoleTable(L, t, 0, &table);
    int closing = 1 + table.hides;
    if (!table.count || e->rows + 2 + closing + (table.count > 1) + after > CONSOLE_ECHO_ROWS) {
        lua_settop(L, top);
        appendConsoleClosed(L, &e->row, t);
        return;
    }
    markConsoleTable(L, e, t, parent, key);
    appendConsoleString(&e->row, "{");
    nextConsoleEchoRow(e, level);
    lua_Integer i = 0;
    for (; i < table.count; i++) {
        int left = i + 1 < table.count, owed = after + closing + left;
        if (e->rows + 1 + owed > CONSOLE_ECHO_ROWS) break;
        int name = pushConsoleEntry(L, t, &table, i), value = name + 1;
        if (i >= table.list) {
            appendConsoleKey(L, e, name, 0);
            appendConsoleString(&e->row, " = ");
        }
        if (!consoleOpens(L, e, value, level + 1)) appendConsolePlain(L, e, value, 1);
        else if (!tryConsoleInline(L, e, value, level + 1, t, name, 1)) appendConsoleRows(L, e, value, level + 1, t, name, owed);
        if (left || table.hides) appendConsoleString(&e->row, ",");
        lua_settop(L, name - 1);
        nextConsoleEchoRow(e, left || table.hides ? level : level - 1);
    }
    if (i < table.count) {
        appendConsoleCount(&e->row, table.count - i);
        if (table.hides) appendConsoleString(&e->row, ",");
        nextConsoleEchoRow(e, table.hides ? level : level - 1);
    }
    if (table.hides) {
        appendConsoleString(&e->row, "<metatable>");
        nextConsoleEchoRow(e, level - 1);
    }
    appendConsoleString(&e->row, "}");
    lua_settop(L, top);
}

static void appendConsoleLines(lua_State *L, ConsoleEcho *e, int v) {
    size_t n;
    const char *text = pushConsoleToString(L, e, v, &n), *end;
    long long lines = 0;
    for (const char *at = text; (at = memchr(at, '\n', n - (size_t)(at - text))); at++) lines++;
    coe5seChargeLuaSteps(L, n / 64);
    for (; (end = memchr(text, '\n', n)); lines--) {
        size_t line = (size_t)(end - text);
        appendConsoleText(&e->row, text, line && end[-1] == '\r' ? line - 1 : line);
        text += line + 1, n -= line + 1;
        int room = CONSOLE_ECHO_ROWS - e->rows - 1;
        if (room > 0) nextConsoleEchoRow(e, 0);
        else appendConsoleString(&e->row, " ");
        if (room < 2 && lines > room) {
            appendConsoleCount(&e->row, lines);
            lua_pop(L, 1);
            return;
        }
    }
    appendConsoleText(&e->row, text, n);
    lua_pop(L, 1);
    if (lua_type(L, v) == LUA_TTABLE && (consoleTableHides(L, v) || countConsoleEntries(L, v, 1))) {
        appendConsoleString(&e->row, " ");
        appendConsoleClosed(L, &e->row, v);
    }
}

static void echoConsoleValues(lua_State *L, int first, int results, const char *line, size_t lineBytes) {
    luaL_checkstack(L, LUA_MINSTACK + 16 * CONSOLE_ECHO_LEVELS, "too many results to print");
    ConsoleEcho *e = lua_newuserdatauv(L, sizeof *e, 0);
    memset(e, 0, sizeof *e);
    lua_newtable(L), e->parents = lua_gettop(L);
    lua_newtable(L), e->keys = lua_gettop(L);
    lua_newtable(L), e->order = lua_gettop(L);
    lua_newtable(L), e->texts = lua_gettop(L);
    e->results = results, e->line = line, e->lineBytes = lineBytes;
    e->width = consoleTextWidth();
    clearConsoleLetterWidths();
    int began = 0;
    for (int i = 0; i < results; i++) {
        int v = first + i, last = i + 1 == results, opened = 0;
        size_t n = e->row.n, more = e->row.more;
        lua_pushinteger(L, i + 1);
        int number = lua_gettop(L);
        if (began) appendConsoleString(&e->row, "    ");
        if (consoleOpens(L, e, v, 1)) {
            int fits = tryConsoleInline(L, e, v, 1, 0, number, 0);
            if (!fits && began && e->rows + 2 <= CONSOLE_ECHO_ROWS) {
                e->row.n = n, e->row.more = more, e->row.text[n] = 0;
                nextConsoleEchoRow(e, 0);
                fits = tryConsoleInline(L, e, v, 1, 0, number, 0);
            }
            int rows = e->rows;
            if (!fits) appendConsoleRows(L, e, v, 1, 0, number, !last);
            opened = e->rows > rows;
        } else if (lua_type(L, v) != LUA_TSTRING && consoleHasText(L, v)) appendConsoleLines(L, e, v);
        else appendConsolePlain(L, e, v, 1);
        began = !opened || last;
        if (!began) nextConsoleEchoRow(e, 0);
        lua_settop(L, number - 1);
    }
    nextConsoleEchoRow(e, 0);
}

// ---- Running a line ----------------------------------------------------------------------------------------
static const char *consoleStopText(int why);
static const char *consoleStopReason(int why);
static void clearConsoleBusy(void);
static void startConsoleBusy(const LuaScript *s);
static void endConsoleBusy(void);
static int consoleBusyShown(void);
static int consoleBusyDraws(void);
static int consoleBusyOnBand(void);
static const char *consoleRunningText(char *out, size_t size);

static const char *consoleEchoLine(const char *text, size_t length, int expression, size_t *n) {
    const char *end = text + length;
    while (text < end && isspace((unsigned char)*text)) text++;
    if (!expression) {
        if (end - text < 7 || memcmp(text, "return", 6) || consoleWordByte((unsigned char)text[6])) return NULL;
        text += 6;
        while (text < end && isspace((unsigned char)*text)) text++;
    }
    while (end > text && (isspace((unsigned char)end[-1]) || end[-1] == ';')) end--;
    *n = (size_t)(end - text);
    if (!*n || *n > CONSOLE_PATH_BYTES || memchr(text, '\n', *n) || memchr(text, '\r', *n)) return NULL;
    for (const char *c = text; c + 1 < end; c++)
        if (c[0] == '-' && c[1] == '-') return NULL;
    return text;
}

typedef struct {
    const char *text;
    size_t length;
} ConsoleChunk;

#define CONSOLE_OWN_FRAME "\n\t[C]: in ?"

static int consoleTraceback(lua_State *L) {
    if (consoleLineSpent(luaScriptOf(L))) return 1;
    const char *message = lua_tostring(L, 1);
    if (!message) {
        if (luaL_callmeta(L, 1, "__tostring") && lua_type(L, -1) == LUA_TSTRING) return 1;
        message = lua_pushfstring(L, "(error object is a %s value)", luaL_typename(L, 1));
    }
    luaL_traceback(L, L, message, 1);
    size_t n, own = strlen(CONSOLE_OWN_FRAME);
    const char *text = lua_tolstring(L, -1, &n);
    if (n >= own && !memcmp(text + n - own, CONSOLE_OWN_FRAME, own)) n -= own;
    lua_pushlstring(L, text, n);
    return 1;
}

static void addConsoleError(const char *text) {
    const char *row = NULL;
    size_t rowBytes = 0, more = 0;
    for (int shown = 0;;) {
        const char *end = strchr(text, '\n');
        size_t n = end ? (size_t)(end - text) : strlen(text);
        if (shown == CONSOLE_ERROR_ROWS) more += n + 1;
        else {
            if (row) addConsoleRowPart(CONSOLE_INK_ERROR, row, rowBytes, 0, 0);
            row = text, rowBytes = n, shown++;
        }
        if (!end) break;
        text = end + 1;
    }
    if (row) addConsoleRowPart(CONSOLE_INK_ERROR, row, rowBytes, more, 0);
}

static int runConsoleChunk(lua_State *L) {
    const ConsoleChunk *c = lua_touserdata(L, 1);
    lua_settop(L, 0);
    lua_pushcfunction(L, consoleTraceback);
    lua_pushliteral(L, "return ");
    lua_pushlstring(L, c->text, c->length);
    lua_concat(L, 2);
    size_t n;
    const char *returned = lua_tolstring(L, 2, &n);
    int rc = luaL_loadbufferx(L, returned, n, CONSOLE_CHUNK_NAME, "t");
    lua_remove(L, 2);
    int expression = rc == LUA_OK;
    if (!expression) {
        lua_pop(L, 1);
        rc = luaL_loadbufferx(L, c->text, c->length, CONSOLE_CHUNK_NAME, "t");
    }
    if (rc != LUA_OK) {
        addConsoleError(lua_tostring(L, -1));
        return 0;
    }
    rc = lua_pcall(L, 0, LUA_MULTRET, 1);
    if (consoleLineSpent(luaScriptOf(L))) {
        addConsoleRows(CONSOLE_INK_ERROR, consoleStopText(consoleLine.spent));
        return 0;
    }
    if (rc != LUA_OK) {
        addConsoleError(lua_type(L, -1) == LUA_TSTRING ? lua_tostring(L, -1) : lua_pushfstring(L, "(error object is a %s value)", luaL_typename(L, -1)));
        return 0;
    }
    int results = lua_gettop(L) - 1;
    if (results <= 0) return 0;
    size_t lineBytes = 0;
    const char *line = consoleEchoLine(c->text, c->length, expression, &lineBytes);
    echoConsoleValues(L, 2, results, line, lineBytes);
    return 0;
}

static void dropDeadConsoleScript(void) {
    if (!console.script || (console.script->L && !console.script->dead)) return;
    console.script = NULL;
}

static const LuaScript *stoppedConsoleState(int lua) {
    const LuaScript *s = lua >= 0 ? luaCallbackScript(lua) : NULL;
    return s && s->dead && !strcmp(s->mod, CONSOLE_SCRIPT_NAME) ? s : NULL;
}

static void dropStoppedConsoleRows(void) {
    for (int i = 0; i < mainButtonCount; i++) {
        const LuaScript *s = stoppedConsoleState(mainButtons[i].lua);
        if (s) dropScriptMenuRows(s), i--;
    }
    for (int i = 0; i < entryCount; i++) {
        const LuaScript *s = entries[i]->type == ENTRY_SCREEN ? stoppedConsoleState(entries[i]->lua) : NULL;
        if (s) dropScriptMenuRows(s), i--;
    }
}

static LuaScript *consoleScript(void) {
    dropDeadConsoleScript();
    if (console.script) return console.script;
    LuaScript *s = calloc(1, sizeof *s);
    if (s) snprintf(s->mod, sizeof s->mod, "%s", CONSOLE_SCRIPT_NAME);
    if (!s || !(s->L = newLuaSandbox(s))) {
        free(s);
        refuseLuaCall(CONSOLE_SCRIPT_NAME, "script", "out_of_memory", "state=console");
        return NULL;
    }
    snprintf(s->commandsName, sizeof s->commandsName, "%s_commands", CONSOLE_SCRIPT_NAME);
    *(LuaScript **)lua_getextraspace(s->L) = s;
    console.script = s;
    writeLog("console_state_made", "state=%s", CONSOLE_SCRIPT_NAME);
    return s;
}

static int consoleTargetAlive(const LuaScript *s) { return s && s->L && !s->dead && !s->retired && !s->stopping; }

static int consoleTargetUsable(const LuaScript *target) { return !target || (consoleTargetAlive(target) && netRoleNow() == NET_ROLE_SINGLE); }

static int dropConsoleTarget(const LuaScript *target) {
    if (consoleTargetUsable(target)) return 0;
    if (target != console.target) {
        if (!consoleTargetAlive(target)) addConsoleRowf(CONSOLE_INK_ERROR, "No running script named %s", target->mod);
        else addConsoleRows(CONSOLE_INK_ERROR, "/mod not available in network games");
        return 1;
    }
    if (!consoleTargetAlive(target)) addConsoleRowf(CONSOLE_INK_NOTE, "%s script no longer running; switched to Console", target->mod);
    else addConsoleRows(CONSOLE_INK_NOTE, "/mod not available in network games; switched to Console");
    console.target = NULL;
    return 1;
}

typedef struct {
    lua_CFunction run;
    void *context;
} ConsoleCall;

static int runConsoleCallInside(lua_State *L) {
    const ConsoleCall *c = lua_touserdata(L, 1);
    lua_settop(L, 0);
    for (int why = CONSOLE_STOP_STEPS; why < CONSOLE_STOP_KINDS; why++) {
        lua_pushstring(L, consoleStopText(why));
        lua_rawsetp(L, LUA_REGISTRYINDEX, &consoleStopKeys[why]);
    }
    lua_pushlightuserdata(L, c->context);
    return c->run(L);
}

static void runConsoleCall(LuaScript *s, lua_CFunction run, void *context, int showError) {
    if (!lua_checkstack(s->L, 3)) {
        if (showError) addConsoleRows(CONSOLE_INK_ERROR, "Lua stack full");
        return;
    }
    long long stepsLeft = s->stepsLeft;
    unsigned long stepsFrame = s->stepsFrame;
    LuaScript *outer = luaRunning;
    consoleLine.script = s;
    consoleLine.spent = 0;
    s->depth++;
    startLuaSteps(s);
    luaRunning = s;
    LuaSiteBefore before = enterLuaSite(SITE_COUNT);
    luaCodeRunning++;
    unitsChangeEpoch++;
    ConsoleCall call = {run, context};
    lua_pushcfunction(s->L, runConsoleCallInside);
    lua_pushlightuserdata(s->L, &call);
    if (showError) {
        startConsoleBusy(s);
        lua_sethook(s->L, luaStepHook, LUA_MASKCOUNT, CONSOLE_HOOK_STEPS);
    }
    int rc = lua_pcall(s->L, 1, 0, 0);
    if (showError) endConsoleBusy();
    unitsChangeEpoch++;
    luaCodeRunning--;
    leaveLuaSite(before);
    luaRunning = outer;
    s->depth--;
    int spent = consoleLine.spent;
    consoleLine.script = NULL;
    consoleLine.spent = 0;
    s->stepsLeft = stepsLeft;
    s->stepsFrame = stepsFrame;
    if (s->L && !s->stopping) lua_sethook(s->L, luaStepHook, LUA_MASKCOUNT, LUA_HOOK_STEPS);
    if (rc != LUA_OK) {
        char line[80];
        if (showError)
            addConsoleRows(CONSOLE_INK_ERROR, spent ? consoleStopText(spent) : lua_type(s->L, -1) == LUA_TSTRING ? lua_tostring(s->L, -1) : formatLuaErrorValue(s->L, line, sizeof line));
        lua_pop(s->L, 1);
    }
    if (spent && showError) writeLogWarning("console_line_stopped", "state=%s reason=%s", s->mod, consoleStopReason(spent));
    closeDeadLuaScript(s);
}

static const char *const CONSOLE_HELP[] = {
    "Type Lua and press Enter to run. Returned values print automatically.",
    "/mod <name>  Run lines in a mod's Lua state (single player and hotseat)",
    "/mod  Switch back to the console state",
    "/clear  Clear output    /reset  Reset the console state",
    "/history <number>  Print the last lines typed, to copy",
    "Keys: Shift+Enter newline, Up/Down history, Tab complete, Ctrl+V paste,",
    "Ctrl+L clear, Ctrl+Shift+C copy output, PgUp/PgDn scroll, Esc close",
};

static const char *consoleNumberedRow(long long row, char *out, size_t size) {
    if (row < 0) {
        ConsoleText mark = {.n = 0};
        appendConsoleCount(&mark, console.rowsDropped);
        snprintf(out, size, "%.31s", mark.text);
        return out;
    }
    long long i = row - console.rowsDropped;
    return i >= 0 && i < console.rowCount ? consoleRowText(consoleRow((int)i), out, size) : NULL;
}

static size_t consolePlaceByte(const char *text, size_t length, size_t at) {
    if (at >= length) return length;
    for (int i = 0; i < 3 && at && ((unsigned char)text[at] & 0xc0) == 0x80; i++) at--;
    return at;
}

static int compareConsolePlaces(ConsolePlace a, ConsolePlace b) {
    if (a.row != b.row) return a.row < b.row ? -1 : 1;
    return a.at < b.at ? -1 : a.at > b.at;
}

static int consoleOutputSelection(ConsolePlace *from, ConsolePlace *to) {
    ConsolePlace ends[2] = {console.selectFrom, console.selectTo};
    for (int i = 0; i < 2; i++)
        if (ends[i].row >= 0 && ends[i].row < console.rowsDropped) ends[i] = (ConsolePlace){console.rowsDropped, 0};
    int order = compareConsolePlaces(ends[0], ends[1]);
    *from = ends[order > 0], *to = ends[order < 0];
    return order != 0;
}

static size_t writeConsoleOutput(char *out, ConsolePlace from, ConsolePlace to) {
    char shown[CONSOLE_ROW_BYTES + 32];
    size_t n = 0;
    int lines = 0;
    for (long long row = from.row; row <= to.row; row++) {
        const char *text = consoleNumberedRow(row, shown, sizeof shown);
        if (!text) continue;
        size_t length = strlen(text), start = row == from.row ? consolePlaceByte(text, length, from.at) : 0;
        size_t end = row == to.row ? consolePlaceByte(text, length, to.at) : length;
        if (lines++) {
            if (out) out[n] = '\n';
            n++;
        }
        if (end <= start) continue;
        if (out) memcpy(out + n, text + start, end - start);
        n += end - start;
    }
    return n;
}

static char *consoleOutputRange(ConsolePlace from, ConsolePlace to, const char *after) {
    size_t n = writeConsoleOutput(NULL, from, to), afterBytes = strlen(after);
    char *text = malloc(n + afterBytes + 1);
    if (!text) return NULL;
    writeConsoleOutput(text, from, to);
    memcpy(text + n, after, afterBytes + 1);
    return text;
}

static char *consoleOutputText(void) {
    ConsolePlace first = {console.rowsDropped ? -1 : 0, 0}, last = {console.rowsDropped + console.rowCount - 1, SIZE_MAX};
    return consoleOutputRange(first, last, console.rowCount ? "\n" : "");
}

static char *readConsoleClipboard(void);
static int (*consoleCopies)(const char *text) = copyTextToClipboard;
static char *(*consolePastes)(void) = readConsoleClipboard;

static void copyConsoleSelection(int cut) {
    ConsoleInput *in = &console.input;
    ConsolePlace first, last;
    size_t from = 0, to = 0;
    char *text = NULL;
    if (consoleInputSelection(in, &from, &to)) {
        text = malloc(to - from + 1);
        if (text) memcpy(text, in->text + from, to - from), text[to - from] = 0;
    } else if (!cut && consoleOutputSelection(&first, &last)) {
        text = consoleOutputRange(first, last, "");
    }
    if (!text) return;
    if (*text) {
        int ok = consoleCopies(text), lines = 1;
        for (const char *c = text; *c; c++) lines += *c == '\n';
        if (!ok) addConsoleRowf(CONSOLE_INK_NOTE, "Copy failed (%d lines)", lines);
        else if (cut) editConsoleInput(CONSOLE_EDIT_WHOLE, from, to, "", 0);
        writeLog("console_selection_copied", "bytes=%zu cut=%d ok=%d", strlen(text), cut, ok);
    }
    free(text);
}

static void copyConsoleOutput(void) {
    char *text = consoleOutputText();
    if (!text) return;
    int ok = consoleCopies(text);
    free(text);
    addConsoleRowf(CONSOLE_INK_NOTE, ok ? "Copied output (%d lines)" : "Copy failed (%d lines)", console.rowCount);
    writeLog("console_output_copied", "rows=%d ok=%d", console.rowCount, ok);
}

static LuaScript *consoleModScript(const char *name) {
    for (int i = 0; i < luaScriptCount; i++)
        if (consoleTargetAlive(luaScripts[i]) && !strcasecmp(luaScripts[i]->mod, name)) return luaScripts[i];
    return NULL;
}

static void listConsoleMods(void) {
    ConsoleText list = {.n = 0};
    appendConsoleString(&list, "Running scripts: ");
    int count = 0;
    for (int i = 0; i < luaScriptCount; i++) {
        if (!consoleTargetAlive(luaScripts[i])) continue;
        if (count++) appendConsoleString(&list, ", ");
        appendConsoleString(&list, luaScripts[i]->mod);
    }
    if (!count) appendConsoleString(&list, "none");
    addConsoleText(CONSOLE_INK_NOTE, list.text, list.n, list.more);
}

static void dropConsoleSelection(void);
static void runConsoleCommand(const char *line) {
    const char *word = line + 1, *arg = word;
    while (*arg && !isspace((unsigned char)*arg)) arg++;
    size_t n = (size_t)(arg - word);
    while (isspace((unsigned char)*arg)) arg++;
    size_t nameBytes = strlen(arg);
    while (nameBytes && isspace((unsigned char)arg[nameBytes - 1])) nameBytes--;
    char name[MOD_NAME_MAX];
    snprintf(name, sizeof name, "%.*s", (int)nameBytes, arg);
    ConsoleText error = {.n = 0};
    if (n == 4 && !strncmp(word, "help", 4)) {
        for (size_t i = 0; i < sizeof CONSOLE_HELP / sizeof CONSOLE_HELP[0]; i++) addConsoleRows(CONSOLE_INK_NOTE, CONSOLE_HELP[i]);
    } else if (n == 5 && !strncmp(word, "clear", 5)) {
        clearConsoleRows();
    } else if (n == 7 && !strncmp(word, "history", 7)) {
        char *end = name;
        long count = name[0] ? strtol(name, &end, 10) : CONSOLE_HISTORY_MAX;
        if (*end || count < 1) addConsoleRows(CONSOLE_INK_ERROR, "/history: needs a number");
        else printConsoleHistory(count > CONSOLE_HISTORY_MAX ? CONSOLE_HISTORY_MAX : (int)count);
    } else if (n == 5 && !strncmp(word, "reset", 5)) {
        if (console.script) retireLuaScript(console.script, "console_reset");
        console.script = NULL;
        console.target = NULL;
        dropConsoleSelection();
        addConsoleRows(CONSOLE_INK_NOTE, "Console state reset");
    } else if (n == 3 && !strncmp(word, "mod", 3)) {
        if (!name[0]) {
            console.target = NULL;
            addConsoleRows(CONSOLE_INK_NOTE, "Switched to Console");
        } else if (netRoleNow() != NET_ROLE_SINGLE) {
            addConsoleRows(CONSOLE_INK_ERROR, "/mod not available in network games");
            writeLogWarning("console_mod_refused", "reason=network_game name=%s", name);
        } else {
            LuaScript *s = nameBytes < sizeof name ? consoleModScript(name) : NULL;
            if (s) {
                console.target = s;
                addConsoleRowf(CONSOLE_INK_NOTE, "Switched to %s", s->mod);
            } else {
                appendConsoleString(&error, "No running script named ");
                appendConsoleCut(&error, arg, nameBytes, sizeof name - 1);
                addConsoleRows(CONSOLE_INK_ERROR, error.text);
                listConsoleMods();
            }
        }
    } else {
        appendConsoleString(&error, "Unknown command /");
        appendConsoleCut(&error, word, n, 64);
        appendConsoleString(&error, " (/help for commands)");
        addConsoleRows(CONSOLE_INK_ERROR, error.text);
    }
}

static const char *consoleSelectionName(void);
static int runConsoleCommands(const char *text, LuaScript *target);
static void consolePromptText(const LuaScript *target, char *out, size_t size) {
    const char *selected = consoleSelectionName(), *mod = target && consoleTargetAlive(target) ? target->mod : "";
    if (mod[0]) snprintf(out, size, "%s%s%s> ", mod, selected[0] ? " " : "", selected);
    else if (selected[0]) snprintf(out, size, "%s> ", selected);
    else snprintf(out, size, CONSOLE_PROMPT);
}

static void runConsoleText(const char *line, LuaScript *target) {
    int command = line[0] == '/', blank = consoleBlank(line);
    if (!command && !blank && dropConsoleTarget(target)) {
        if (!console.input.length) consoleSetInput(&console.input, line);
        writeLog("console_line_not_run", "state=%s reason=script_gone", target->mod);
        return;
    }
    char prompt[CONSOLE_PROMPT_BYTES];
    consolePromptText(target, prompt, sizeof prompt);
    size_t promptBytes = strlen(prompt), lineBytes = strlen(line);
    char *echo = malloc(promptBytes + lineBytes + 1);
    if (echo) {
        memcpy(echo, prompt, promptBytes);
        memcpy(echo + promptBytes, line, lineBytes + 1);
        addConsoleRows(CONSOLE_INK_INPUT, echo);
        free(echo);
    }
    writeLog("console_line", "state=%s text=%s", target ? target->mod : CONSOLE_SCRIPT_NAME, line);
    if (command) {
        runConsoleCommand(line);
        return;
    }
    if (blank || runConsoleCommands(line, target)) return;
    LuaScript *s = target ? target : consoleScript();
    if (!s) {
        addConsoleRows(CONSOLE_INK_ERROR, "not enough memory");
        return;
    }
    ConsoleChunk chunk = {line, lineBytes};
    runConsoleCall(s, runConsoleChunk, &chunk, 1);
}

static int enterConsoleLine(const char *line) {
    if (line[0] != '/') {
        if (console.pending) return 0;
        console.pending = strdup(line);
        if (!console.pending) return 0;
        console.pendingTarget = console.target;
    }
    addConsoleHistory(line);
    saveConsoleHistory();
    touchConsoleInput();
    emptyConsoleSteps(&console.undo), emptyConsoleSteps(&console.redo);
    console.historyAt = console.historyCount;
    free(console.draft);
    console.draft = NULL;
    if (line[0] == '/') {
        console.scroll = console.scrollPart = 0;
        runConsoleText(line, console.target);
    }
    return 1;
}

static int consoleInAiTurn(void) {
    int active, controller = activeTurnController(&active);
    return messageBoxRefusal(0, 0, aiSiteRunning(), active, controller) != NULL;
}

static void clearConsoleLineInput(void) {
    memset(keysHeld, 0, sizeof keysHeld);
    memset(keyStateWritten, 0, sizeof keyStateWritten);
    memset(GAME_PTR(RVA_KEY_STATE), 0, KEY_STATE_SIZE);
    G32(RVA_KEY_BUFFER_LAST) = -1;
    G32(RVA_BUTTONS_HELD) = G32(RVA_PRESSED) = G32(RVA_MOUSE_BUTTONS) = 0;
    SdlKeyboardStateFn keyboard = sdlKeyboardState();
    int count = 0;
    const unsigned char *state = keyboard ? keyboard(&count) : NULL;
    if (!state || count <= 0) return;
    if (count > SDL_SCANCODE_COUNT) count = SDL_SCANCODE_COUNT;
    for (int i = 0; i < count; i++) console.held[i] = state[i] && !testFieldText.held[i];
}

static void giveConsolePointerBack(void);
static void holdConsolePointer(void);
static void runPendingConsoleLine(void) {
    if (!console.pending || console.running) return;
    if (consoleInAiTurn()) return;
    char *line = console.pending;
    console.pending = NULL;
    unsigned long frames = gameFrames;
    clearConsoleBusy();
    if (console.presses) giveConsolePointerBack();
    console.drag = CONSOLE_DRAG_NONE;
    console.running = 1;
    console.scroll = console.scrollPart = 0;
    runConsoleText(line, console.pendingTarget);
    console.running = 0;
    if (console.presses) holdConsolePointer();
    free(line);
    if (gameFrames != frames || consoleBusyShown()) clearConsoleLineInput();
}

// ---- Keys -------------------------------------------------------------------------------------------------
// @platform-split clipboard_read: Windows reads CF_UNICODETEXT with OpenClipboard, Mac NSPasteboard through the Objective-C runtime
static char *readConsoleClipboard(void) {
    char *text = NULL;
#ifdef _WIN32
    if (!OpenClipboard(NULL)) return NULL;
    HANDLE data = GetClipboardData(CF_UNICODETEXT);
    const WCHAR *wide = data ? (const WCHAR *)GlobalLock(data) : NULL;
    if (wide) {
        int n = WideCharToMultiByte(CP_UTF8, 0, wide, -1, NULL, 0, NULL, NULL);
        if (n > 0 && (text = malloc((size_t)n))) WideCharToMultiByte(CP_UTF8, 0, wide, -1, text, n, NULL, NULL);
        GlobalUnlock(data);
    }
    CloseClipboard();
#else
    void *(*getClass)(const char *) = (void *(*)(const char *))dlsym(RTLD_DEFAULT, "objc_getClass");
    void *(*selector)(const char *) = (void *(*)(const char *))dlsym(RTLD_DEFAULT, "sel_registerName");
    void *send = dlsym(RTLD_DEFAULT, "objc_msgSend");
    if (!getClass || !selector || !send) return NULL;
    void *boardClass = getClass("NSPasteboard"), *stringClass = getClass("NSString");
    if (!boardClass || !stringClass) return NULL;
    void *(*sendNoArgs)(void *, void *) = (void *(*)(void *, void *))send;
    void *(*sendText)(void *, void *, const char *) = (void *(*)(void *, void *, const char *))send;
    void *(*sendOne)(void *, void *, void *) = (void *(*)(void *, void *, void *))send;
    const char *(*sendUtf8)(void *, void *) = (const char *(*)(void *, void *))send;
    void *board = sendNoArgs(boardClass, selector("generalPasteboard"));
    void *type = sendText(stringClass, selector("stringWithUTF8String:"), "public.utf8-plain-text");
    void *string = board && type ? sendOne(board, selector("stringForType:"), type) : NULL;
    const char *utf8 = string ? sendUtf8(string, selector("UTF8String")) : NULL;
    if (utf8) text = strdup(utf8);
#endif
    return text;
}

static void pasteIntoConsole(void) {
    char *text = consolePastes();
    if (!text) return;
    size_t kept = 0;
    for (size_t i = 0; text[i]; i++)
        if (text[i] != '\r' && (text[i] == '\n' || text[i] == '\t' || (unsigned char)text[i] >= 0x20)) text[kept++] = text[i];
    text[kept] = 0;
    if (kept && !editConsoleInput(CONSOLE_EDIT_WHOLE, console.input.cursor, console.input.cursor, text, kept)) addConsoleRows(CONSOLE_INK_NOTE, "Paste too long");
    free(text);
}

static int consoleCtrlHeld(unsigned mod) { return (mod & SDL_KMOD_GUI) || ((mod & SDL_KMOD_CTRL) && !(mod & SDL_KMOD_ALT)); }

static int consoleKeyTypes(int sym, unsigned mod) {
    int keypad = (sym >= SDLK_KP_DIVIDE && sym <= SDLK_KP_PERIOD && sym != SDLK_KP_ENTER) || sym == SDLK_KP_EQUALS || sym == SDLK_KP_COMMA;
    return (keypad || (sym >= ' ' && sym != SDLK_DELETE_KEY && sym < SDLK_NAMED_KEYS)) && !consoleCtrlHeld(mod);
}

static int findConsoleCursorRow(int by, size_t *to);

static void consoleKeyDown(int sym, unsigned mod, int repeat) {
    ConsoleInput *in = &console.input;
    int ctrl = consoleCtrlHeld(mod), shift = (mod & SDL_KMOD_SHIFT) != 0;
    size_t at = in->cursor, from = at, to = at;
    int drops = !shift && consoleInputSelection(in, &from, &to);
    if (sym == KEY_ESC) {
        if (!repeat) closeConsole();
    } else if (sym == KEY_ENTER || sym == SDLK_KP_ENTER) {
        if (shift) editConsoleInput(CONSOLE_EDIT_WHOLE, at, at, "\n", 1);
        else if (!repeat) {
            char *line = strdup(in->text);
            if (!line) return;
            consoleSetInput(in, "");
            if (!enterConsoleLine(line)) consoleSetInput(in, line);
            free(line);
        }
    } else if (sym == KEY_BACKSPACE) {
        editConsoleInput(CONSOLE_EDIT_ERASED, ctrl ? consoleWordStart(in->text, at) : consolePrevChar(in->text, at), at, "", 0);
    } else if (sym == SDLK_DELETE_KEY) {
        editConsoleInput(CONSOLE_EDIT_ERASED, at, ctrl ? consoleWordEnd(in->text, in->length, at) : consoleNextChar(in->text, in->length, at), "", 0);
    } else if (sym == SDLK_LEFT_KEY) {
        moveConsoleCursor(ctrl ? consoleWordStart(in->text, at) : drops ? from : consolePrevChar(in->text, at), shift);
    } else if (sym == SDLK_RIGHT_KEY) {
        moveConsoleCursor(ctrl ? consoleWordEnd(in->text, in->length, at) : drops ? to : consoleNextChar(in->text, in->length, at), shift);
    } else if (sym == SDLK_HOME_KEY) {
        if (ctrl && !shift) scrollConsole(INT_MAX);
        else moveConsoleCursor(0, shift);
    } else if (sym == SDLK_END_KEY) {
        if (ctrl && !shift) scrollConsole(-INT_MAX);
        else moveConsoleCursor(in->length, shift);
    } else if (sym == SDLK_UP_KEY || sym == SDLK_DOWN_KEY) {
        int by = sym == SDLK_UP_KEY ? -1 : 1;
        size_t row;
        if (drops) moveConsoleCursor(by < 0 ? from : to, 0);
        else if (findConsoleCursorRow(by, &row)) moveConsoleCursor(row, shift);
        else if (shift) moveConsoleCursor(by < 0 ? 0 : in->length, 1);
        else showConsoleHistory(console.historyAt + by);
    } else if (sym == SDLK_PAGEUP_KEY) {
        scrollConsole(consoleRowsShown());
    } else if (sym == SDLK_PAGEDOWN_KEY) {
        scrollConsole(-consoleRowsShown());
    } else if (sym == KEY_TAB) {
        if (!repeat && consoleTargetUsable(console.target)) completeConsoleName(console.target ? console.target : consoleScript());
    } else if (ctrl && sym == 'v') {
        if (!repeat) pasteIntoConsole();
    } else if (ctrl && sym == 'l') {
        clearConsoleRows();
    } else if (ctrl && shift && sym == 'c') {
        if (!repeat) copyConsoleOutput();
    } else if (ctrl && (sym == 'c' || sym == 'x')) {
        if (!repeat) copyConsoleSelection(sym == 'x');
    } else if (ctrl && sym == 'a') {
        moveConsoleCursor(0, 0);
        moveConsoleCursor(in->length, 1);
    } else if (ctrl && sym == 'z') {
        takeConsoleStep(shift ? &console.redo : &console.undo, shift ? &console.undo : &console.redo);
    } else if (ctrl && sym == 'y') {
        takeConsoleStep(&console.redo, &console.undo);
    } else if (ctrl && sym == 'u') {
        editConsoleInput(CONSOLE_EDIT_WHOLE, 0, at, "", 0);
    }
}

static void keepConsolePointer(const unsigned char *event);
static void startConsoleDrag(int clicks);
static void dragConsoleSelection(void);

static int consoleTakesEvent(const void *raw) {
    if (!raw) return 0;
    const unsigned char *event = raw;
    unsigned type;
    memcpy(&type, event, sizeof type);
    if (type == SDL_WINDOW_EVENT) {
        if (event[SDL_EVENT_WINDOW_EVENT] == SDL_FOCUS_LOST || event[SDL_EVENT_WINDOW_EVENT] == SDL_FOCUS_GAINED) {
            memset(console.held, 0, sizeof console.held);
            console.toggleScan = 0;
            if (console.presses) giveConsolePointerBack();
            console.presses = 0;
            console.drag = CONSOLE_DRAG_NONE;
        }
        return 0;
    }
    if (type == SDL_TEXT_INPUT) {
        const char *text = (const char *)event + SDL_EVENT_TEXT;
        if (console.swallowText) {
            console.swallowText = 0;
            return 1;
        }
        if (console.running) return 0;
        if (!console.open) {
            if (!consoleTextOpens(consoleKeyValue(), text) || gameTextFieldShown() || !consoleMayOpen()) return 0;
            console.toggleScan = console.lastScan;
            openConsole();
            return 1;
        }
        if (isCommittedUtf8(event + SDL_EVENT_TEXT)) editConsoleInput(CONSOLE_EDIT_TYPED, console.input.cursor, console.input.cursor, text, strlen(text));
        console.blinkFrom = terrainDumpNowMs();
        return 1;
    }
    if (type == SDL_TEXT_EDITING) return console.open && !console.running;
    if (type == SDL_MOUSE_MOTION) {
        if (!console.presses || console.running) return 0;
        keepConsolePointer(event);
        return 1;
    }
    if (type == SDL_MOUSE_BUTTON_UP) {
        int button = event[SDL_EVENT_BUTTON], took = console.presses >> (button & 7) & 1;
        if (!took) return 0;
        keepConsolePointer(event);
        if (button == 1 && console.drag) {
            dragConsoleSelection();
            console.drag = CONSOLE_DRAG_NONE;
        }
        console.presses &= ~(1 << (button & 7));
        if (!console.presses) giveConsolePointerBack();
        return 1;
    }
    if (type == SDL_MOUSE_WHEEL || type == SDL_MOUSE_BUTTON_DOWN) {
        if (!console.open || console.running) return 0;
        float py;
        memcpy(&py, GAME_PTR(RVA_UI_MOUSE_Y), 4);
        int over = py < consoleBandHeight();
        if (type == SDL_MOUSE_WHEEL) {
            if (!over) return 0;
            int y;
            memcpy(&y, event + SDL_EVENT_WHEEL_Y, sizeof y);
            scrollConsole(y * 3);
            console.pointerMoved = 1;
            return 1;
        }
        int windowY;
        memcpy(&windowY, event + SDL_EVENT_MOUSE_Y, sizeof windowY);
        int button = event[SDL_EVENT_BUTTON];
        if (!console.presses && !consoleBandHolds(windowY)) return 0;
        if (!console.presses) holdConsolePointer();
        console.presses |= 1 << (button & 7);
        keepConsolePointer(event);
        if (button == 1) startConsoleDrag(event[SDL_EVENT_CLICKS]);
        return 1;
    }
    if (type != SDL_KEY_DOWN && type != SDL_KEY_UP) return 0;
    int scan, sym;
    unsigned short mod;
    memcpy(&scan, event + SDL_EVENT_SCANCODE, sizeof scan);
    memcpy(&sym, event + SDL_EVENT_SYM, sizeof sym);
    memcpy(&mod, event + SDL_EVENT_MOD, sizeof mod);
    int slot = scan >= 0 && scan < SDL_SCANCODE_COUNT;
    if (type == SDL_KEY_UP) {
        int took = slot && console.held[scan];
        if (slot) console.held[scan] = 0;
        if (scan == console.toggleScan) console.toggleScan = 0;
        return took;
    }
    int repeat = event[SDL_EVENT_REPEAT];
    if (!repeat) console.lastScan = scan;
    int value = consoleKeyValue(), named = keyNamedName(keyBase(value)) != NULL;
    int opens = consoleKeyOpens(value, scan, named ? keySymToCode(sym) : 0, sym, mod);
    int plain = !keyModifier(value) && !named;
    if (!console.open && !console.running && opens && !repeat && !gameTextFieldShown() && consoleMayOpen()) {
        if (slot) console.held[scan] = 1;
        console.toggleScan = scan;
        console.swallowText = plain;
        openConsole();
        return 1;
    }
    if (!console.open || console.running) {
        if (!slot || !console.held[scan]) return 0;
        console.held[scan] = (unsigned char)repeat;
        if (repeat) console.swallowText = consoleKeyTypes(sym, mod);
        return repeat;
    }
    if (isWindowKey(sym, mod)) return 0;
    if (slot) console.held[scan] = 1;
    console.blinkFrom = terrainDumpNowMs();
    if (repeat && scan && scan == console.toggleScan) {
        console.swallowText = plain;
        return 1;
    }
    if (opens && !(value == CONSOLE_KEY_DEFAULT && (mod & SDL_KMOD_SHIFT))) {
        console.swallowText = plain;
        if (!repeat) {
            console.toggleScan = scan;
            closeConsole();
        }
        return 1;
    }
    consoleKeyDown(sym, mod, repeat);
    return 1;
}

static void consoleEndOfEvents(void) {
    console.swallowText = 0;
    if (console.open && (!consoleOn() || netRoleNow() == NET_ROLE_OFFICIAL)) closeConsole();
    if (!console.running) dropDeadConsoleScript();
    if (console.drag && !console.running) dragConsoleSelection();
    runPendingConsoleLine();
}

// ---- Drawing ---------------------------------------------------------------------------------------------
static const float CONSOLE_INKS[CONSOLE_INK_KINDS][4] = {
    {0.95f, 0.88f, 0.62f, 1.0f},
    {0.92f, 0.92f, 0.92f, 1.0f},
    {1.00f, 0.50f, 0.45f, 1.0f},
    {0.70f, 0.72f, 0.76f, 0.9f},
    {0.80f, 0.72f, 0.50f, 0.75f},
};

static void drawConsoleText(float x, float y, const char *text, size_t n, int ink) {
    char row[CONSOLE_DRAW_BYTES + 1];
    if (n > CONSOLE_DRAW_BYTES) n = consolePrevChar(text, CONSOLE_DRAW_BYTES + 1);
    memcpy(row, text, n);
    row[n] = 0;
    consoleSpaceTabs(row, n);
    noteTextLookedUp(row, n + 1);
    const float *c = CONSOLE_INKS[ink];
    drawUiText(x, y, CONSOLE_TEXT_SIZE, row, c[0], c[1], c[2], c[3]);
}

#define CONSOLE_LETTER_REPEATS 31
_Static_assert(2 * CONSOLE_LETTER_REPEATS + 1 <= FALLBACK_MAX_RUNS, "a measured letter's runs fit the font fallback");
#define CONSOLE_LETTERS_KEPT 1021
static struct { unsigned letter; double width; } consoleLetterWidths[CONSOLE_LETTERS_KEPT];
static void clearConsoleLetterWidths(void) { memset(consoleLetterWidths, 0, sizeof consoleLetterWidths); }
static double consoleLetterWidth(const char *text, size_t n) {
    char letter[5] = {*text == '\t' ? ' ' : *text}, spaced[1 + 5 * CONSOLE_LETTER_REPEATS + 1] = " ", beside[4 * CONSOLE_LETTER_REPEATS + 1];
    if (n > 1) memcpy(letter, text, n < sizeof letter ? n : sizeof letter - 1);
    unsigned key;
    memcpy(&key, letter, sizeof key);
    int slot = (int)(key % CONSOLE_LETTERS_KEPT), space = letter[0] == ' ';
    if (consoleLetterWidths[slot].letter == key) return consoleLetterWidths[slot].width;
    size_t at = 1, besideAt = 0;
    for (int i = 0; i < CONSOLE_LETTER_REPEATS; i++) {
        at += (size_t)snprintf(spaced + at, sizeof spaced - at, "%s ", space ? "" : letter);
        besideAt += (size_t)snprintf(beside + besideAt, sizeof beside - besideAt, "%s", letter);
    }
    double w = (measureUiText(spaced, CONSOLE_TEXT_SIZE) - measureUiText(" ", CONSOLE_TEXT_SIZE)) / CONSOLE_LETTER_REPEATS;
    if (!space) w -= consoleLetterWidth(" ", 1);
    if (letter[0] & 0x80) w = fmax(w, measureUiText(beside, CONSOLE_TEXT_SIZE) / CONSOLE_LETTER_REPEATS);
    if (w < 0) w = 0;
    consoleLetterWidths[slot].letter = key, consoleLetterWidths[slot].width = w;
    return w;
}

static double consoleLettersWidth(const char *text, size_t length) {
    double w = 0;
    for (size_t at = 0, next; at < length; at = next) {
        next = consoleNextChar(text, length, at);
        w += consoleLetterWidth(text + at, next - at);
    }
    return w;
}

static size_t consoleLettersFit(const char *text, size_t length, double width) {
    double w = 0;
    size_t at = 0;
    while (at < length) {
        size_t next = consoleNextChar(text, length, at);
        w += consoleLetterWidth(text + at, next - at);
        if (w > width || next > CONSOLE_DRAW_BYTES) break;
        at = next;
    }
    return at;
}

static size_t consoleRowFit(const char *text, size_t length, double width) {
    size_t fit = consoleLettersFit(text, length, width);
    if (fit == length) return fit;
    if (!fit) return consoleNextChar(text, length, 0);
    for (size_t k = fit; k > fit / 2; k--)
        if (text[k - 1] == ' ' || text[k - 1] == '\t') return k;
    return fit;
}

// ---- The typed line's rows ----------------------------------------------------------------------------
typedef struct {
    size_t start, end;
} ConsoleInputRow;
#define CONSOLE_INPUT_ROWS_NEAR (2 * CONSOLE_INPUT_ROWS - 1)

static float consoleInputWidth(char *out, size_t size, float *promptWidth) {
    float width = consoleTextWidth();
    consolePromptText(console.target, out, size);
    *promptWidth = 0;
    if (width <= 0) return 0;
    size_t n = strlen(out);
    if (consoleLettersFit(out, n, width / 2) < n) {
        double room = width / 2 - consoleLettersWidth(CONSOLE_PROMPT_CUT, strlen(CONSOLE_PROMPT_CUT));
        memcpy(out + consoleLettersFit(out, n, room), CONSOLE_PROMPT_CUT, sizeof CONSOLE_PROMPT_CUT);
    }
    double w = measureUiText(out, CONSOLE_TEXT_SIZE);
    if (w > 0) *promptWidth = (float)w;
    return width;
}

static float consoleInputRowX(size_t start, float promptWidth) { return start ? 0 : promptWidth; }

static size_t consoleInputRowEnd(const ConsoleInput *in, size_t start, float width, float promptWidth) {
    const char *text = in->text + start, *lineBreak = memchr(text, '\n', in->length - start);
    size_t left = lineBreak ? (size_t)(lineBreak - text) : in->length - start;
    return start + (width > 0 ? consoleRowFit(text, left, width - consoleInputRowX(start, promptWidth)) : left);
}

static int layOutConsoleInput(const ConsoleInput *in, float width, float promptWidth, ConsoleInputRow rows[CONSOLE_INPUT_ROWS_NEAR],
                              int *at) {
    size_t start = in->cursor;
    for (int lines = 0;; lines++, start--) {
        while (start && in->text[start - 1] != '\n') start--;
        if (!start || lines == CONSOLE_INPUT_ROWS - 1) break;
    }
    int count = 0;
    *at = -1;
    for (;;) {
        if (*at < 0 && count == CONSOLE_INPUT_ROWS) {
            memmove(rows, rows + 1, sizeof rows[0] * (CONSOLE_INPUT_ROWS - 1));
            count--;
        }
        size_t end = consoleInputRowEnd(in, start, width, promptWidth);
        int wraps = end < in->length && in->text[end] != '\n';
        rows[count++] = (ConsoleInputRow){start, end};
        if (*at < 0 && in->cursor <= end && !(wraps && in->cursor == end)) *at = count - 1;
        if (end == in->length || (*at >= 0 && count == *at + CONSOLE_INPUT_ROWS)) return count;
        start = wraps ? end : end + 1;
    }
}

static int findConsoleCursorRow(int by, size_t *place) {
    const ConsoleInput *in = &console.input;
    ConsoleInputRow rows[CONSOLE_INPUT_ROWS_NEAR];
    char prompt[CONSOLE_PROMPT_BYTES];
    float promptWidth;
    int at;
    clearConsoleLetterWidths();
    float width = consoleInputWidth(prompt, sizeof prompt, &promptWidth);
    int count = layOutConsoleInput(in, width, promptWidth, rows, &at), to = at + by;
    if (to < 0 || to >= count) return 0;
    double x = consoleLettersWidth(in->text + rows[at].start, in->cursor - rows[at].start) +
               consoleInputRowX(rows[at].start, promptWidth) - consoleInputRowX(rows[to].start, promptWidth);
    *place = rows[to].start + consoleLettersFit(in->text + rows[to].start, rows[to].end - rows[to].start, x);
    int wraps = rows[to].end < in->length && in->text[rows[to].end] != '\n';
    if (wraps && *place == rows[to].end) *place = consolePrevChar(in->text, *place);
    return 1;
}

static size_t consoleInputRowBefore(const ConsoleInput *in, size_t start, float width, float promptWidth) {
    if (!start) return 0;
    size_t row = start - 1;
    while (row && in->text[row - 1] != '\n') row--;
    for (;;) {
        size_t end = consoleInputRowEnd(in, row, width, promptWidth), next = end < in->length && in->text[end] != '\n' ? end : end + 1;
        if (next >= start) return row;
        row = next;
    }
}

static float measureConsoleText(const char *text) {
    double width = measureUiText(text, CONSOLE_TEXT_SIZE);
    return width > 0 ? (float)width : 0;
}

// ---- The band's layout and the mouse -------------------------------------------------------------------
typedef struct {
    long long row;
    size_t start, end;
} ConsolePiece;

typedef struct {
    char prompt[CONSOLE_PROMPT_BYTES];
    float promptWidth;
    ConsoleInputRow rows[CONSOLE_INPUT_ROWS_NEAR];
    int first, last, at;
    float floor, ceiling;
    ConsolePiece pieces[CONSOLE_PIECES_MAX];
    int count, whole;
} ConsoleView;

static float consoleInputRowY(const ConsoleView *v, int i) { return CONSOLE_PAD + (float)(v->last - i) * CONSOLE_ROW_HEIGHT; }

static void layOutConsoleInputRows(ConsoleView *v) {
    const ConsoleInput *in = &console.input;
    float width = consoleInputWidth(v->prompt, sizeof v->prompt, &v->promptWidth);
    if (console.inputHeld && (console.inputHeldWidth != width || console.inputTop > in->length)) console.inputHeld = 0;
    if (!console.inputHeld) {
        int count = layOutConsoleInput(in, width, v->promptWidth, v->rows, &v->at);
        v->first = v->at - CONSOLE_INPUT_ROWS / 2;
        if (v->first > count - CONSOLE_INPUT_ROWS) v->first = count - CONSOLE_INPUT_ROWS;
        if (v->first < 0) v->first = 0;
        v->last = v->first + CONSOLE_INPUT_ROWS < count ? v->first + CONSOLE_INPUT_ROWS - 1 : count - 1;
        return;
    }
    v->first = 0, v->last = -1, v->at = -1;
    for (size_t start = console.inputTop; v->last < CONSOLE_INPUT_ROWS - 1;) {
        size_t end = consoleInputRowEnd(in, start, width, v->promptWidth);
        int wraps = end < in->length && in->text[end] != '\n';
        v->rows[++v->last] = (ConsoleInputRow){start, end};
        if (in->cursor >= start && in->cursor <= end) v->at = v->last;
        if (end == in->length) break;
        start = wraps ? end : end + 1;
    }
}

static void layOutConsoleOutput(ConsoleView *v) {
    float width = consoleTextWidth();
    int room = (int)((v->ceiling - v->floor) / CONSOLE_ROW_HEIGHT), index = console.rowCount - 1 - console.scroll;
    if (room > CONSOLE_PIECES_MAX) room = CONSOLE_PIECES_MAX;
    v->count = 0;
    for (int *below = &console.scrollPart, none = 0; index >= 0 && v->count < room; index--, below = &none) {
        ConsoleRow *row = consoleRow(index);
        char shown[CONSOLE_ROW_BYTES + 32];
        const char *text = consoleRowText(row, shown, sizeof shown);
        row->height = 0;
        int height = consoleRowHeight(row, width);
        if (*below >= height) *below = height - 1;
        size_t length = strlen(text), at = 0;
        int place = v->count + height - *below;
        do {
            size_t fit = consoleRowFit(text + at, length - at, width);
            place--;
            if (place >= 0 && place < room) v->pieces[place] = (ConsolePiece){console.rowsDropped + index, at, at + fit};
            at += fit;
        } while (at < length);
        v->count += height - *below;
    }
    if (v->count > room) v->count = room;
    else if (index < 0) v->whole = 1;
    if (v->whole && console.rowsDropped) {
        char mark[32];
        v->whole = v->count < room;
        if (v->whole) v->pieces[v->count++] = (ConsolePiece){-1, 0, strlen(consoleNumberedRow(-1, mark, sizeof mark))};
    }
}

static int layOutConsole(ConsoleView *v) {
    float bandH = consoleBandHeight();
    memset(v, 0, sizeof *v);
    if (consoleTextWidth() <= 0 || bandH <= 0) return 0;
    layOutConsoleInputRows(v);
    v->floor = consoleInputRowY(v, v->first) + CONSOLE_ROW_HEIGHT + 2;
    v->ceiling = bandH - CONSOLE_PAD - CONSOLE_ROW_HEIGHT - 4;
    layOutConsoleOutput(v);
    return 1;
}

static double consolePieceScale(const char *text, size_t n) {
    char row[CONSOLE_DRAW_BYTES + 1];
    if (n > CONSOLE_DRAW_BYTES) n = CONSOLE_DRAW_BYTES;
    memcpy(row, text, n);
    row[n] = 0;
    consoleSpaceTabs(row, n);
    double drawn = measureConsoleText(row), letters = consoleLettersWidth(text, n);
    return drawn > 0 && letters > 0 ? drawn / letters : 1;
}

static size_t consoleByteAt(const char *text, size_t n, double x, int under) {
    double scale = consolePieceScale(text, n), left = 0;
    size_t at = 0;
    while (at < n) {
        size_t next = consoleNextChar(text, n, at);
        double w = consoleLetterWidth(text + at, next - at) * scale;
        if (x < left + (under ? w : w / 2)) break;
        left += w;
        at = next;
    }
    return under && at == n ? consolePrevChar(text, n) : at;
}

static int consoleLetterKind(unsigned char c) { return c == '\n' ? 3 : consoleWordByte(c) ? 2 : isspace(c) != 0; }

static void findConsoleUnit(const char *text, size_t length, size_t at, int unit, size_t *from, size_t *to) {
    *from = *to = at;
    if (unit == 1) return;
    if (unit == 2) {
        int kind = consoleLetterKind((unsigned char)text[at]);
        if (kind == 3) return;
        while (*from && consoleLetterKind((unsigned char)text[*from - 1]) == kind) --*from;
        while (*to < length && consoleLetterKind((unsigned char)text[*to]) == kind) ++*to;
        return;
    }
    while (*from && text[*from - 1] != '\n') --*from;
    const char *lineBreak = memchr(text + at, '\n', length - at);
    *to = lineBreak ? (size_t)(lineBreak - text) + 1 : length;
}

static float consolePointerX(void) {
    int width = G32(RVA_SDL_WINDOW_W) > 0 ? G32(RVA_SDL_WINDOW_W) : G32(RVA_WINDOW_W);
    return width > 0 ? (float)console.pointerX * (float)G32(RVA_SCREEN_W) / (float)width : 0;
}
static float consolePointerY(void) {
    int height = G32(RVA_SDL_WINDOW_H) > 0 ? G32(RVA_SDL_WINDOW_H) : G32(RVA_WINDOW_H);
    return height > 0 ? (float)(height - console.pointerY) * (float)G32(RVA_SCREEN_H) / (float)height : 0;
}

static int findConsolePointerUnit(const ConsoleView *v, int drag, int unit, ConsolePlace *from, ConsolePlace *to) {
    float y = consolePointerY() + 1;
    double x = consolePointerX() - CONSOLE_PAD;
    if (drag == CONSOLE_DRAG_INPUT) {
        const ConsoleInput *in = &console.input;
        int i = v->last - (int)floorf((y - CONSOLE_PAD) / CONSOLE_ROW_HEIGHT);
        i = i < v->first ? v->first : i > v->last ? v->last : i;
        size_t start = v->rows[i].start;
        size_t at = start + consoleByteAt(in->text + start, v->rows[i].end - start, x - consoleInputRowX(start, v->promptWidth), unit > 1);
        findConsoleUnit(in->text, in->length, at, unit, &from->at, &to->at);
        from->row = to->row = 0;
        return 1;
    }
    if (!v->count) return 0;
    int i = (int)floorf((y - v->floor) / CONSOLE_ROW_HEIGHT);
    const ConsolePiece *piece = &v->pieces[i < 0 ? 0 : i >= v->count ? v->count - 1 : i];
    char shown[CONSOLE_ROW_BYTES + 32];
    const char *text = consoleNumberedRow(piece->row, shown, sizeof shown);
    if (!text) return 0;
    size_t length = strlen(text), at = piece->start + consoleByteAt(text + piece->start, piece->end - piece->start, x, unit > 1);
    findConsoleUnit(text, length, at, unit, &from->at, &to->at);
    if (from->at == length && unit == 1) from->at = SIZE_MAX;
    if (to->at == length) to->at = SIZE_MAX;
    from->row = to->row = piece->row;
    return 1;
}

static void selectToConsolePointer(const ConsoleView *v) {
    ConsolePlace from, to, fixed = console.dragFrom, moving;
    if (!findConsolePointerUnit(v, console.drag, console.dragUnit, &from, &to)) return;
    if (compareConsolePlaces(from, console.dragFrom) < 0) fixed = console.dragTo, moving = from;
    else moving = to;
    if (console.drag == CONSOLE_DRAG_OUTPUT) {
        console.selectFrom = fixed, console.selectTo = moving;
        return;
    }
    console.input.anchor = fixed.at, console.input.cursor = moving.at;
    console.input.marked = 1;
    console.blinkFrom = terrainDumpNowMs();
}

static void startConsoleDrag(int clicks) {
    ConsoleView v;
    ConsoleInput *in = &console.input;
    clearConsoleLetterWidths();
    if (!layOutConsole(&v)) return;
    float y = consolePointerY();
    int shift = console.held[SDL_SCANCODE_LSHIFT] || console.held[SDL_SCANCODE_RSHIFT];
    int drag = y < v.floor - 1 ? CONSOLE_DRAG_INPUT : y < v.ceiling ? CONSOLE_DRAG_OUTPUT : CONSOLE_DRAG_NONE;
    console.dragUnit = shift || clicks < 2 ? 1 : clicks == 2 ? 2 : 3;
    if (!drag || !findConsolePointerUnit(&v, drag, console.dragUnit, &console.dragFrom, &console.dragTo)) return;
    if (drag == CONSOLE_DRAG_INPUT) {
        if (shift) console.dragFrom.at = console.dragTo.at = in->marked ? in->anchor : in->cursor;
        touchConsoleInput();
        console.inputHeld = 1, console.inputTop = v.rows[v.first].start, console.inputHeldWidth = consoleTextWidth();
    } else {
        if (shift && compareConsolePlaces(console.selectFrom, console.selectTo)) console.dragFrom = console.dragTo = console.selectFrom;
        in->marked = 0;
    }
    console.drag = drag;
    console.dragScrolled = terrainDumpNowMs();
    console.pointerMoved = 0;
    selectToConsolePointer(&v);
}

static void dragConsoleSelection(void) {
    ConsoleView v;
    clearConsoleLetterWidths();
    if (!layOutConsole(&v)) return;
    int input = console.drag == CONSOLE_DRAG_INPUT;
    float y = consolePointerY(), low = (input ? CONSOLE_PAD : v.floor) - 1, high = input ? v.floor - 1 : v.ceiling;
    float past = y < low ? low - y : y > high ? y - high : 0;
    unsigned long long now = terrainDumpNowMs();
    if (past > 0 && now - console.dragScrolled >= CONSOLE_DRAG_MS) {
        console.dragScrolled = now;
        console.pointerMoved = 1;
        for (int rows = 1 + (int)(past / (4 * CONSOLE_ROW_HEIGHT)); rows > 0; rows--) {
            if (y > high && input) console.inputTop = consoleInputRowBefore(&console.input, console.inputTop, consoleTextWidth(), v.promptWidth);
            else if (input && v.rows[v.last].end < console.input.length) console.inputTop = v.rows[1].start;
            else if (!input && !(y > high && v.whole)) scrollConsole(y > high ? 1 : -1);
            if (!layOutConsole(&v)) return;
        }
    }
    if (!console.pointerMoved) return;
    console.pointerMoved = 0;
    selectToConsolePointer(&v);
}

static void keepConsolePointer(const unsigned char *event) {
    int x, y;
    memcpy(&x, event + SDL_EVENT_MOUSE_X, sizeof x);
    memcpy(&y, event + SDL_EVENT_MOUSE_Y, sizeof y);
    if (x != console.pointerX || y != console.pointerY) console.pointerMoved = 1;
    console.pointerX = x, console.pointerY = y;
}

static void holdConsolePointer(void) {
    int width = G32(RVA_WINDOW_W), height = G32(RVA_WINDOW_H), x = G32(RVA_MOTION_X), y = G32(RVA_MOTION_Y);
    if (width <= 0 || height <= 0) return;
    int side = width / 100 + 1, end = height / 100 + 1;
    G32(RVA_MOTION_X) = x < side ? side : x > width - side ? width - side : x;
    G32(RVA_MOTION_Y) = y < end ? end : y > height - end ? height - end : y;
}

static void giveConsolePointerBack(void) {
    int width = G32(RVA_SDL_WINDOW_W), height = G32(RVA_SDL_WINDOW_H);
    G32(RVA_MOTION_X) = width > 0 ? console.pointerX * G32(RVA_WINDOW_W) / width : console.pointerX;
    G32(RVA_MOTION_Y) = height > 0 ? console.pointerY * G32(RVA_WINDOW_H) / height : console.pointerY;
    int slot = G32(RVA_HOVER_SLOT);
    if (slot >= 0 && slot <= G32(RVA_GUI_LAST_SLOT))
        G32(RVA_TOOLTIP_SHOWN) = G32(RVA_GUI_TABLE + (unsigned)slot * GUI_STRIDE + GUI_ELEMENT_TOOLTIP);
    G32(RVA_HOVER_SLOT) = -1;
}

// ---- Drawing the band ----------------------------------------------------------------------------------
static void drawConsoleSelection(float x, float y, const char *text, size_t n, size_t from, size_t to, int goesOn) {
    if (from >= to && !goesOn) return;
    double scale = consolePieceScale(text, n), left = consoleLettersWidth(text, from) * scale;
    double right = consoleLettersWidth(text, to) * scale + (goesOn ? consoleLetterWidth(" ", 1) : 0);
    drawUiRect(x + (float)left, y - 1, (float)(right - left), CONSOLE_ROW_HEIGHT, 0.75f, 0.64f, 0.38f, CONSOLE_SELECT_ALPHA);
}

static size_t consolePieceByte(size_t at, size_t start, size_t end) { return at < start ? 0 : (at > end ? end : at) - start; }

static void drawConsoleHeader(float x, float w, float height, float y, const char *title, const char *hint) {
    drawUiRect(x, 0, w, height, 0.04f, 0.04f, 0.05f, CONSOLE_BAND_ALPHA);
    drawUiRect(x, height - 1.5f, w, 1.5f, 0.75f, 0.64f, 0.38f, 0.7f);
    drawConsoleText(x + CONSOLE_PAD, y, title, strlen(title), CONSOLE_INK_INPUT);
    drawConsoleText(x + w - CONSOLE_PAD - measureConsoleText(hint), y, hint, strlen(hint), CONSOLE_INK_NOTE);
}

static void drawConsoleStrip(float screenW, const char *hint) {
    const char *title = "CoE5SE Console";
    float hintW = 2 * CONSOLE_PAD + measureConsoleText(hint), w = hintW + measureConsoleText(title) + CONSOLE_STRIP_GAP;
    if (w > screenW) {
        title = "";
        w = hintW;
    }
    drawConsoleHeader(screenW - w, w, CONSOLE_STRIP_HEIGHT, CONSOLE_PAD / 2, title, hint);
    drawUiRect(screenW - w, 0, 1.5f, CONSOLE_STRIP_HEIGHT - 1.5f, 0.75f, 0.64f, 0.38f, 0.7f);
}

static void drawConsole(void) {
    if (!console.open && !consoleBusyDraws()) return;
    float screenW = (float)G32(RVA_SCREEN_W), bandH = consoleBandHeight();
    if (screenW <= 2 * CONSOLE_PAD || bandH <= 0) return;
    char running[64];
    consoleRunningText(running, sizeof running);
    if (console.running && !consoleBusyOnBand()) {
        drawConsoleStrip(screenW, running);
        return;
    }
    ConsoleView v;
    clearConsoleLetterWidths();
    if (!layOutConsole(&v)) return;
    if (console.presses) G32(RVA_TOOLTIP_SHOWN) = -1;
    drawConsoleHeader(0, screenW, bandH, v.ceiling + 4, "CoE5SE Console", console.pending || console.running ? running : "/help  Esc");
    const ConsoleInput *in = &console.input;
    size_t from = 0, to = 0;
    consoleInputSelection(in, &from, &to);
    int shown = !((terrainDumpNowMs() - console.blinkFrom) / CONSOLE_BLINK_MS % 2);
    for (int i = v.last; i >= v.first; i--) {
        size_t start = v.rows[i].start, end = v.rows[i].end;
        const char *text = in->text + start;
        float x = CONSOLE_PAD + consoleInputRowX(start, v.promptWidth), y = consoleInputRowY(&v, i);
        if (!start) drawConsoleText(CONSOLE_PAD, y, v.prompt, strlen(v.prompt), CONSOLE_INK_INPUT);
        drawConsoleSelection(x, y, text, end - start, consolePieceByte(from, start, end), consolePieceByte(to, start, end),
                             from <= end && to > end && in->text[end] == '\n');
        drawConsoleText(x, y, text, end - start, CONSOLE_INK_INPUT);
        if (i != v.at || !shown) continue;
        char before[CONSOLE_DRAW_BYTES + 1];
        size_t n = in->cursor - start;
        memcpy(before, text, n);
        before[n] = 0;
        consoleSpaceTabs(before, n);
        drawUiRect(x + measureConsoleText(before), y - 1, 1.2f, CONSOLE_ROW_HEIGHT - 2, 0.95f, 0.88f, 0.62f, 0.9f);
    }
    ConsolePlace first, last;
    int selected = consoleOutputSelection(&first, &last);
    for (int i = 0; i < v.count; i++) {
        const ConsolePiece *piece = &v.pieces[i];
        char row[CONSOLE_ROW_BYTES + 32];
        const char *text = consoleNumberedRow(piece->row, row, sizeof row);
        if (!text) continue;
        size_t length = strlen(text), start = piece->start, end = piece->end;
        float y = v.floor + (float)i * CONSOLE_ROW_HEIGHT;
        if (selected && piece->row >= first.row && piece->row <= last.row) {
            size_t a = piece->row == first.row ? consolePlaceByte(text, length, first.at) : 0;
            size_t b = piece->row == last.row ? consolePlaceByte(text, length, last.at) : length;
            drawConsoleSelection(CONSOLE_PAD, y, text + start, end - start, consolePieceByte(a, start, end), consolePieceByte(b, start, end),
                                 end == length && piece->row < last.row);
        }
        drawConsoleText(CONSOLE_PAD, y, text + start, end - start, piece->row < 0 ? CONSOLE_INK_NOTE : consoleRow((int)(piece->row - console.rowsDropped))->ink);
    }
    if (console.scroll || console.scrollPart) {
        int newer = console.scrollPart, all = 0;
        for (int i = 0; i < console.rowCount; i++) {
            int height = consoleRowHeight(consoleRow(i), consoleTextWidth());
            all += height;
            if (i > console.rowCount - 1 - console.scroll) newer += height;
        }
        float trackH = v.ceiling - v.floor, share = (float)consoleRowsShown() / (float)all;
        if (share > 1) share = 1;
        float barH = trackH * share, barY = v.floor + (trackH - barH) * (float)newer / (float)(all - 1);
        drawUiRect(screenW - 4, barY, 2.5f, barH, 0.75f, 0.64f, 0.38f, 0.8f);
    }
}
