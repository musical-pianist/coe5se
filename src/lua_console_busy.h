#pragma once

#define CONSOLE_BUSY_MS        2000
#define CONSOLE_BUSY_PUMP_MS   100
#define CONSOLE_BUSY_DRAW_MS   500
#define CONSOLE_BUSY_CALLS     16
#define CONSOLE_BUSY_EVENTS    64
#define SDL_EVENT_SIZE         56
#define SDL_QUIT_EVENT         0x100
#define SDL_WINDOW_CLOSE       14
#define SDL_CONTROLLER_BUTTON_DOWN 0x651
#define SDL_JOYSTICK_BUTTON_DOWN   0x603
enum { SDL_ADD_EVENT, SDL_PEEK_EVENT, SDL_GET_EVENT };

// ---- The texts ----------------------------------------------------------------------------------------------
#define CONSOLE_RUNNING_TEXT      "Running..."
#define CONSOLE_RUNNING_SLOW_TEXT "Running, %d s   Esc: Stop"
static const struct { const char *reason, *text; } CONSOLE_STOPS[CONSOLE_STOP_KINDS] = {
    [CONSOLE_STOP_NONE] = {"", ""},
    [CONSOLE_STOP_STEPS] = {"step_limit", "Line stopped: step limit (" LUA_STEP_LIMIT_TEXT " steps)"},
    [CONSOLE_STOP_ESC] = {"esc", "Line stopped: Esc"},
    [CONSOLE_STOP_WINDOW] = {"window_close", "Line stopped: game window closed"},
};
static const char *consoleStopText(int why) { return CONSOLE_STOPS[why].text; }
static const char *consoleStopReason(int why) { return CONSOLE_STOPS[why].reason; }

// ---- The line's clock ---------------------------------------------------------------------------------------
static struct {
    int depth;
    int shown;
    int calls;
    unsigned long startFrames, frames;
    unsigned long long since, pumped, drawn;
} consoleBusy;
static int consoleBusyFrames;
static unsigned long long (*consoleClock)(void) = terrainDumpNowMs;

static void clearConsoleBusy(void) { memset(&consoleBusy, 0, sizeof consoleBusy); }
static void startConsoleBusy(const LuaScript *s) {
    clearConsoleBusy();
    consoleBusy.depth = s->depth;
    consoleBusy.startFrames = consoleBusy.frames = gameFrames;
    consoleBusy.since = consoleClock();
}
static int consoleBusyShown(void) { return consoleBusy.shown; }

static int consoleBusyDraws(void) { return consoleBusyFrame && consoleBusy.frames == gameFrames; }
static int consoleBusyOnBand(void) { return consoleBusyDraws() && console.open && consoleBusy.startFrames == gameFrames; }

static const char *consoleRunningText(char *out, size_t size) {
    if (consoleBusyDraws()) snprintf(out, size, CONSOLE_RUNNING_SLOW_TEXT, (int)((consoleClock() - consoleBusy.since) / 1000));
    else snprintf(out, size, "%s", CONSOLE_RUNNING_TEXT);
    return out;
}

// ---- SDL's events -------------------------------------------------------------------------------------------
typedef int (*SdlPeepEventsFn)(void *events, int count, int action, unsigned minType, unsigned maxType);
static SdlPeepEventsFn sdlPeepEvents(void) { return (SdlPeepEventsFn)SDL_FUNCTION("SDL_PeepEvents", RVA_SDL_PEEP_EVENTS_SLOT); }

static void pumpSdlEvents(void) {
    void (*pump)(void) = (void (*)(void))SDL_FUNCTION("SDL_PumpEvents", RVA_SDL_PUMP_EVENTS_SLOT);
    if (pump) pump();
}

static int dropSdlEvents(SdlPeepEventsFn peep, unsigned type) {
    _Alignas(8) unsigned char events[CONSOLE_BUSY_EVENTS][SDL_EVENT_SIZE];
    _Alignas(8) unsigned char move[SDL_EVENT_SIZE];
    int esc = 0, moved = 0;
    for (int count; (count = peep(events, CONSOLE_BUSY_EVENTS, SDL_GET_EVENT, type, type)) > 0;) {
        if (type == SDL_MOUSE_MOTION) {
            memcpy(move, events[count - 1], SDL_EVENT_SIZE);
            moved = 1;
        }
        for (int i = 0; type == SDL_KEY_DOWN && i < count; i++) {
            int sym;
            memcpy(&sym, events[i] + SDL_EVENT_SYM, sizeof sym);
            esc |= sym == KEY_ESC && !events[i][SDL_EVENT_REPEAT];
        }
    }
    if (moved) peep(move, 1, SDL_ADD_EVENT, 0, 0);
    return esc;
}

static int sdlCloseWaits(SdlPeepEventsFn peep) {
    _Alignas(8) unsigned char events[CONSOLE_BUSY_EVENTS][SDL_EVENT_SIZE];
    if (peep(events, 1, SDL_PEEK_EVENT, SDL_QUIT_EVENT, SDL_QUIT_EVENT) > 0) return 1;
    int count = peep(events, CONSOLE_BUSY_EVENTS, SDL_PEEK_EVENT, SDL_WINDOW_EVENT, SDL_WINDOW_EVENT);
    for (int i = 0; i < count; i++)
        if (events[i][SDL_EVENT_WINDOW_EVENT] == SDL_WINDOW_CLOSE) return 1;
    return 0;
}

static int takeConsoleBusyEvents(void) {
    static const unsigned TYPES[] = {SDL_TEXT_EDITING, SDL_TEXT_INPUT, SDL_MOUSE_MOTION, SDL_MOUSE_BUTTON_DOWN, SDL_MOUSE_WHEEL,
                                     SDL_JOYSTICK_BUTTON_DOWN, SDL_CONTROLLER_BUTTON_DOWN};
    SdlPeepEventsFn peep = sdlPeepEvents();
    if (!peep) return CONSOLE_STOP_NONE;
    int esc = dropSdlEvents(peep, SDL_KEY_DOWN);
    for (size_t i = 0; i < sizeof TYPES / sizeof TYPES[0]; i++) dropSdlEvents(peep, TYPES[i]);
    return sdlCloseWaits(peep) ? CONSOLE_STOP_WINDOW : esc ? CONSOLE_STOP_ESC : CONSOLE_STOP_NONE;
}

// ---- The frame ----------------------------------------------------------------------------------------------
#ifdef __APPLE__
#define GAME_MARK(rva) G8(rva)
#else
#define GAME_MARK(rva) G32(rva)
#endif

// @platform-split rand_state: Windows reads the state of the exe's static C runtime, Mac works it out from one draw of libc's rand
#ifdef __APPLE__
static unsigned gameRandState(void) { return (unsigned)((unsigned long long)rand() * 1407677000u % 0x7fffffffu); }
static void setGameRandState(unsigned state) { srand(state); }
#else
static unsigned gameRandState(void) { return previewCrtRandState(); }
static void setGameRandState(unsigned state) { GAME_FN(void (*)(unsigned), RVA_CRT_SRAND)(state); }
#endif

static void setWaitingBudgetsAside(int aside) {
    for (int i = 0; i <= luaScriptCount; i++) {
        LuaScript *s = i < luaScriptCount ? luaScripts[i] : console.script;
        if (!s || !s->L || !s->depth || s->stopping || consoleLineRuns(s)) continue;
        if (aside) {
            s->stepsLeftAside = s->stepsLeft;
            s->stepsFrameAside = s->stepsFrame;
            s->hookStepsAside = coe5seSwapHookSteps(s->L, LUA_HOOK_STEPS);
            s->stepsFrame = gameFrames - 1;
        } else {
            s->stepsLeft = s->stepsLeftAside;
            s->stepsFrame = s->stepsFrameAside;
            coe5seSwapHookSteps(s->L, s->hookStepsAside);
        }
    }
}

static void drawConsoleBusyFrame(void) {
    unsigned dice = gameRandState();
    int closeAsked = GAME_MARK(RVA_WINDOW_CLOSE_ASKED), layoutAsked = GAME_MARK(RVA_LAYOUT_ASKED);
    int width = G32(RVA_SCREEN_W), height = G32(RVA_SCREEN_H);
    G32(RVA_KEY_BUFFER_LAST) = -1;
    G32(RVA_BUTTONS_HELD) = G32(RVA_PRESSED) = G32(RVA_MOUSE_BUTTONS) = 0;
    consoleBusyFrame = 1;
    setWaitingBudgetsAside(1);
    GAME_FN(WaitForClickFn, RVA_WAIT_FOR_CLICK)(0, 0);
    setWaitingBudgetsAside(0);
    consoleBusyFrame = 0;
    if (closeAsked) GAME_MARK(RVA_WINDOW_CLOSE_ASKED) = 1;
    if (layoutAsked || width != G32(RVA_SCREEN_W) || height != G32(RVA_SCREEN_H)) GAME_MARK(RVA_LAYOUT_ASKED) = 1;
    setGameRandState(dice);
}

static int answerSlowConsole(const char *state, unsigned long long now, int draws) {
    if (!consoleBusy.shown) writeLog("console_line_slow", "state=%s ms=%llu", state, now - consoleBusy.since);
    consoleBusy.shown = 1;
    int why = takeConsoleBusyEvents();
    if (why || !draws || now - consoleBusy.drawn < CONSOLE_BUSY_DRAW_MS) return why;
    drawConsoleBusyFrame();
    consoleBusyFrames++;
    consoleBusy.drawn = consoleClock();
    return CONSOLE_STOP_NONE;
}

static void startConsoleBlockBusy(void) {
    clearConsoleBusy();
    consoleBusy.frames = consoleBusy.startFrames = gameFrames;
    consoleBusy.since = consoleClock();
}
static int watchConsoleBlock(const char *state, int draws) {
    unsigned long long now = consoleClock();
    if (consoleBusy.frames != gameFrames) consoleBusy.frames = gameFrames, consoleBusy.since = now;
    if (now - consoleBusy.since < CONSOLE_BUSY_MS || now - consoleBusy.pumped < CONSOLE_BUSY_PUMP_MS) return CONSOLE_STOP_NONE;
    consoleBusy.pumped = now;
    pumpSdlEvents();
    return answerSlowConsole(state, now, draws);
}

static void watchConsoleLine(lua_State *L, LuaScript *s) {
    if (!consoleBusy.depth || consoleBusyFrame) return;
    consoleBusy.calls = 0;
    if (consoleLineSpent(s)) {
        raiseConsoleStop(L);
        return;
    }
    unsigned long long now = consoleClock();
    if (consoleBusy.frames != gameFrames) {
        consoleBusy.frames = gameFrames;
        consoleBusy.since = now;
    }
    if (now - consoleBusy.since < CONSOLE_BUSY_MS || now - consoleBusy.pumped < CONSOLE_BUSY_PUMP_MS) return;
    consoleBusy.pumped = now;
    pumpSdlEvents();
    if (!consoleLineRuns(s) || s->depth != consoleBusy.depth) return;
    int why = answerSlowConsole(s->mod, now, 1);
    if (why) spendConsoleLine(L, s, why);
}
static void countConsoleLineCall(lua_State *L, LuaScript *s) {
    if (++consoleBusy.calls >= CONSOLE_BUSY_CALLS) watchConsoleLine(L, s);
}

static void endConsoleBusy(void) {
    consoleBusy.depth = 0;
    if (!consoleBusy.shown) return;
    pumpSdlEvents();
    takeConsoleBusyEvents();
}
