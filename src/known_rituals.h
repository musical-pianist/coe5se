// @platform-split known_rituals: Windows runs each site in a stub near the game, Mac in CoE5SE's code from the header padding
#pragma once

#define KNOWN_RITUALS_WIDE 96
_Static_assert(KNOWN_RITUALS_WIDE == KNOWN_RITUALS_INDEXES, "a script's index reaches every entry");
#define KNOWN_RITUALS_TAIL (KNOWN_RITUALS_WIDE - COMMANDER_KNOWN_RITUALS_MAX)
_Static_assert(KNOWN_RITUALS_TAIL * 2 <= COMMANDER_SIZE, "a commander's tail fits the record's stride");

static unsigned char *knownRitualTails;
static int knownRitualsWide;

static int knownRitualsMax(void) { return knownRitualsWide ? KNOWN_RITUALS_WIDE : COMMANDER_KNOWN_RITUALS_MAX; }

static short *knownRitualEntry(int c, int i) {
    size_t record = (size_t)c * COMMANDER_SIZE;
    if (i < COMMANDER_KNOWN_RITUALS_MAX) return (short *)GAME_PTR(RVA_COMMANDER_KNOWN_RITUALS + record) + i;
    return (short *)(knownRitualTails + record) + (i - COMMANDER_KNOWN_RITUALS_MAX);
}

static int knownRitualCount(int c) {
    int n = 0;
    while (n < knownRitualsMax() && *knownRitualEntry(c, n) > 0) n++;
    return n;
}

__declspec(dllexport) int coe5seKnownRitual(int c, int i) {
    if (c < 0 || c >= COMMANDER_TABLE_MAX || i < 0 || i >= knownRitualsMax()) return 0;
    int ritual = *knownRitualEntry(c, i);
    return ritual > 0 ? ritual : 0;
}

static long long knownRitualsShift(void) {
    return (long long)(knownRitualTails - GAME_PTR(RVA_COMMANDER_KNOWN_RITUALS)) - COMMANDER_KNOWN_RITUALS_MAX * 2;
}

// ---- The game's functions CoE5SE runs whole ----
static int commanderForgetRitualPort(int c, int ritual) {
    const char *(*name)(int) = GAME_FN(const char *(*)(int), RVA_COMMANDER_THE_NAME);
    void (*trace)(const char *, ...) = GAME_FN(void (*)(const char *, ...), RVA_TRACE);
    if (c < 0 || c >= COMMANDER_TABLE_MAX) return 0;
    trace("%s forget rit %d\n", name(c), ritual);
    if (ritual < 1) return 0;
    int i = 0, max = knownRitualsMax();
    while (i < max && *knownRitualEntry(c, i) > 0 && *knownRitualEntry(c, i) != ritual) i++;
    if (i == max || *knownRitualEntry(c, i) != ritual) return 0;
    trace("%s forget success\n", name(c));
    for (; i + 1 < max; i++) *knownRitualEntry(c, i) = *knownRitualEntry(c, i + 1);
    *knownRitualEntry(c, max - 1) = 0;
    return 1;
}

// ---- The patches ----
#define KNOWN_PATCH_BYTES 16
typedef struct {
    unsigned rva;
    int size;
    unsigned char game[KNOWN_PATCH_BYTES], ours[KNOWN_PATCH_BYTES];
} KnownRitualPatch;

#ifndef __APPLE__
enum { KNOWN_LOOP, KNOWN_STORE, KNOWN_LOAD, KNOWN_READ_A, KNOWN_READ_B, KNOWN_READ_C, KNOWN_READ_D, KNOWN_NET_GET, KNOWN_FORGET };
#define KNOWN_RAX 0
#define KNOWN_RCX 1
#define KNOWN_RDX 2
#define KNOWN_RBX 3
typedef struct { unsigned rva; unsigned char kind, reg; } KnownSite;
static const KnownSite KNOWN_SITES[] = {
    {RVA_AI_KNOWN_RITUALS_COUNT, KNOWN_LOOP, KNOWN_RAX},
    {RVA_SAVE_COMMANDER_RITUALS_BOUND, KNOWN_LOOP, KNOWN_RBX},
    {RVA_NET_GET_RITUALS_BOUND, KNOWN_NET_GET, KNOWN_RBX},
    {RVA_RITUAL_SCREEN_KNOWN_BOUND, KNOWN_LOOP, KNOWN_RAX},
    {RVA_RITUAL_SCREEN_KNOWN_BOUND_2, KNOWN_LOOP, KNOWN_RAX},
    {RVA_NEW_SCHOOL_KNOWN_BOUND, KNOWN_LOOP, KNOWN_RCX},
    {RVA_LEARN_RITUAL_BOUND, KNOWN_LOOP, KNOWN_RAX},
    {RVA_KNOWS_RITUAL_BOUND, KNOWN_LOOP, KNOWN_RAX},
    {RVA_LEVEL_RITUALS_KNOWN_BOUND, KNOWN_LOOP, KNOWN_RCX},
    {RVA_LEVEL_RITUALS_KNOWN_BOUND_2, KNOWN_LOOP, KNOWN_RDX},
    {RVA_LEVEL_RITUALS_NEXTTOO_BOUND, KNOWN_LOOP, KNOWN_RAX},
    {RVA_START_RITUALS_KNOWN_BOUND, KNOWN_LOOP, KNOWN_RAX},
    {RVA_START_RITUALS_KNOWN_BOUND_2, KNOWN_LOOP, KNOWN_RCX},
    {RVA_START_RITUALS_NEXTTOO_BOUND, KNOWN_LOOP, KNOWN_RAX},
    {RVA_PLAYER_RITUAL_FLAGS_BOUND, KNOWN_LOOP, KNOWN_RDX},
    {RVA_CAN_CAST_NEWRIT_KNOWN_BOUND, KNOWN_LOOP, KNOWN_RCX},
    {RVA_LEARN_RITUAL_STORE, KNOWN_STORE, KNOWN_RDX},
    {RVA_LEVEL_RITUALS_NEXTTOO_STORE, KNOWN_STORE, KNOWN_RAX},
    {RVA_START_RITUALS_NEXTTOO_STORE, KNOWN_STORE, KNOWN_RAX},
    {RVA_LOAD_COMMANDER_RITUALS_BOUND, KNOWN_LOAD, KNOWN_RAX},
    {RVA_AI_CANDIDATE_READ_A, KNOWN_READ_A, KNOWN_RCX},
    {RVA_AI_CANDIDATE_READ_B, KNOWN_READ_B, KNOWN_RCX},
    {RVA_AI_CANDIDATE_READ_C, KNOWN_READ_C, KNOWN_RAX},
    {RVA_AI_CANDIDATE_READ_D, KNOWN_READ_D, KNOWN_RCX},
    {RVA_COMMANDER_FORGET_RITUAL, KNOWN_FORGET, 0},
};
#define KNOWN_SITE_COUNT (int)(sizeof KNOWN_SITES / sizeof KNOWN_SITES[0])
#define KNOWN_PATCH_COUNT KNOWN_SITE_COUNT
#define KNOWN_STUB_BYTES 80

static int knownCompareSize(const unsigned char *at) {
    int rex = (at[0] & 0xf0) == 0x40;
    return at[rex] == 0x83 && (at[rex + 1] & 0xf8) == 0xf8 && at[rex + 2] == COMMANDER_KNOWN_RITUALS_MAX ? rex + 3 : 0;
}
static int knownStoreSize(const unsigned char *at) {
    for (int size = 6; size <= 9; size++)
        if (at[0] == 0x66 && knownCompareSize(at + size) && at[size + knownCompareSize(at + size)] == 0x7d) return size;
    return 0;
}
static int knownRunSize(const KnownSite *s, const unsigned char *at) {
    int compare = knownCompareSize(at), known = 0;
    switch (s->kind) {
    case KNOWN_LOOP:
    case KNOWN_NET_GET: return compare && at[compare] == 0x7c ? compare + 2 : 0;
    case KNOWN_LOAD: return compare == 4 && at[4] == 0x7d ? 6 : 0;
    case KNOWN_STORE: return knownStoreSize(at);
    case KNOWN_FORGET: return at[0] == 0x40 && at[1] == 0x55 && at[2] == 0x56 && at[3] == 0x48 && at[4] == 0x83 ? 7 : 0;
    default: known = at[1] == 0x0f && (at[2] == 0xbf || at[2] == 0xb7) && (at[0] & 0xf0) == 0x40;
    }
    return known ? 9 : 0;
}

static void stubAddTo(StubCode *c, int reg, long long value) {
    int imm = (int)value;
    STUB(c, 0x48, 0x81, (unsigned char)(0xc0 | reg));
    stubBytes(c, &imm, 4);
}
static void stubCompareWith(StubCode *c, const unsigned char *at, int size, unsigned char limit) {
    stubBytes(c, at, size - 1);
    STUB(c, limit);
}
#define KNOWN_JNE_ADD 0x75, 7
#define KNOWN_JL_ADD  0x7c, 7

static int buildKnownStub(const KnownSite *s, unsigned char *at, unsigned char *stub, long long shift) {
    StubCode code = {stub, 0, {0}, 0}, *c = &code;
    int compare = knownCompareSize(at), run = knownRunSize(s, at);
    long long half = shift / 2;
    switch (s->kind) {
    case KNOWN_LOOP: {
        unsigned char *loop = at + run + (signed char)at[compare + 1];
        stubBytes(c, at, compare);
        stubJumpTo(c, 0x8c, loop);
        STUB(c, KNOWN_JNE_ADD);
        stubAddTo(c, s->reg, shift);
        stubCompareWith(c, at, compare, KNOWN_RITUALS_WIDE);
        stubJumpTo(c, 0x8c, loop);
        stubJumpTo(c, 0, at + run);
        return c->n;
    }
    case KNOWN_NET_GET: {
        int tail = (int)shift;
        stubBytes(c, at, compare);
        stubJumpTo(c, 0x8c, at + run + (signed char)at[compare + 1]);
        STUB(c, 0x66, 0xc7, 0x83);
        stubBytes(c, &tail, 4);
        STUB(c, 0, 0);
        stubJumpTo(c, 0, at + run);
        return c->n;
    }
    case KNOWN_STORE: {
        const unsigned char *test = at + run;
        int testSize = knownCompareSize(test), zeroSize = at[run + testSize + 1];
        unsigned char *zero = at + run + testSize + 2, *end = zero + zeroSize;
        stubBytes(c, test, testSize);
        STUB(c, 0x7e, 7);
        stubAddTo(c, s->reg, half);
        stubBytes(c, at, run);
        stubCompareWith(c, test, testSize, KNOWN_RITUALS_WIDE);
        stubJumpTo(c, 0x8d, end);
        stubBytes(c, test, testSize);
        STUB(c, KNOWN_JNE_ADD);
        stubAddTo(c, s->reg, half);
        stubBytes(c, zero, zeroSize);
        stubJumpTo(c, 0, end);
        return c->n;
    }
    case KNOWN_LOAD: {
        unsigned char *store = at + run, *skip = store + at[5];
        stubBytes(c, at, compare);
        stubJumpTo(c, 0x8c, store);
        stubCompareWith(c, at, compare, KNOWN_RITUALS_WIDE);
        stubJumpTo(c, 0x8d, skip);
        stubBytes(c, store, 7);
        stubAddTo(c, s->reg, half);
        stubBytes(c, store + 7, 5);
        stubJumpTo(c, 0, skip);
        return c->n;
    }
    case KNOWN_READ_A: STUB(c, 0x83, 0xf8, COMMANDER_KNOWN_RITUALS_MAX); break;
    case KNOWN_READ_B: STUB(c, 0x83, 0xff, COMMANDER_KNOWN_RITUALS_MAX); break;
    case KNOWN_READ_C:
        STUB(c, 0x4c, 0x29, 0xf0, 0x48, 0x83, 0xf8, COMMANDER_KNOWN_RITUALS_MAX, 0x4a, 0x8d, 0x04, 0x30);
        break;
    case KNOWN_READ_D:
        STUB(c, 0x48, 0x6b, 0xdb, 0x96, 0x48, 0x01, 0xcb, 0x48, 0x83, 0xfb, COMMANDER_KNOWN_RITUALS_MAX);
        break;
    default: {
        int length;
        return buildPortStub((void *)commanderForgetRitualPort, stub, &length);
    }
    }
    STUB(c, KNOWN_JL_ADD);
    stubAddTo(c, s->reg, half);
    stubBytes(c, at, run);
    stubJumpTo(c, 0, at + run);
    return c->n;
}

static const char *buildKnownRitualPatches(KnownRitualPatch *patches) {
    long long shift = knownRitualsShift();
    if (shift % 2 || shift < INT32_MIN || shift > INT32_MAX) return "out_of_reach";
    unsigned char *stubs = allocNearBytes(gameBase + RVA_TEXT_SECTION, KNOWN_SITE_COUNT * KNOWN_STUB_BYTES);
    if (!stubs) return "no_memory";
    for (int i = 0; i < KNOWN_SITE_COUNT; i++) {
        unsigned char *at = gameBase + KNOWN_SITES[i].rva, *stub = stubs + i * KNOWN_STUB_BYTES;
        KnownRitualPatch *p = &patches[i];
        p->rva = KNOWN_SITES[i].rva, p->size = knownRunSize(&KNOWN_SITES[i], at);
        if (!p->size || buildKnownStub(&KNOWN_SITES[i], at, stub, shift) > KNOWN_STUB_BYTES) return "unexpected_instruction";
        int rel = (int)(stub - (at + 5));
        memcpy(p->game, at, (size_t)p->size);
        memset(p->ours, 0x90, sizeof p->ours);
        p->ours[0] = 0xe9;
        memcpy(p->ours + 1, &rel, 4);
    }
    makePagesReadExecute(stubs, KNOWN_SITE_COUNT * KNOWN_STUB_BYTES);
    return NULL;
}

static int (*knownPatchWrite)(void *address, const void *bytes, size_t size) = writeGameCode;

#else
enum { KNOWN_FIND, KNOWN_FLAGS, KNOWN_COUNT, KNOWN_SAVE, KNOWN_NET_GET, KNOWN_APPEND, KNOWN_GUARD, KNOWN_REDIRECT, KNOWN_LIMIT, KNOWN_FORGET };
typedef struct { unsigned rva; unsigned char kind, list; short less; unsigned char value, found; } KnownSite;
#define KNOWN_IN_RECORD 0x4c
#define KNOWN_AT_LAST   (0x4c - 126)
static const KnownSite KNOWN_SITES[] = {
    {RVA_RITUAL_SCREEN_KNOWN_BOUND + 4, KNOWN_FIND, 26, 0, 19, 12},
    {RVA_RITUAL_SCREEN_KNOWN_BOUND_2 + 4, KNOWN_FIND, 26, 0, 28, 12},
    {RVA_NEW_SCHOOL_KNOWN_BOUND + 4, KNOWN_FIND, 15, 0, 0, 12},
    {RVA_NEW_SCHOOL_KNOWN_BOUND_B + 4, KNOWN_FIND, 12, 0, 0, 12},
    {RVA_LEVEL_RITUALS_KNOWN_BOUND + 4, KNOWN_FIND, 26, 0, 22, 12},
    {RVA_LEVEL_RITUALS_KNOWN_BOUND_2 + 4, KNOWN_FIND, 27, 0, 28, 12},
    {RVA_START_RITUALS_KNOWN_BOUND + 4, KNOWN_FIND, 26, 0, 24, 12},
    {RVA_START_RITUALS_KNOWN_BOUND_2 + 4, KNOWN_FIND, 26, 0, 23, 12},
    {RVA_KNOWS_RITUAL_BOUND + 4, KNOWN_FIND, 9, 0, 24, 16},
    {RVA_CAN_CAST_NEWRIT_KNOWN_BOUND + 4, KNOWN_FIND, 25, 0, 22, 12},
    {RVA_UNKNOWN_RITUAL_KNOWN_BOUND_B + 4, KNOWN_FIND, 24, 0, 22, 12},
    {RVA_PLAYER_RITUAL_FLAGS_BOUND + 4, KNOWN_FLAGS, 11, 0, 0, 0},
    {RVA_TOP_BAR_RITUAL_FLAGS_BOUND + 4, KNOWN_FLAGS, 11, 0, 0, 0},
    {RVA_AI_KNOWN_RITUALS_COUNT + 4, KNOWN_COUNT, 8, 0, 0, 0},
    {RVA_AI_CANDIDATE_READ_A, KNOWN_REDIRECT, 0, 0, 0, 0},
    {RVA_AI_CANDIDATE_READ_B, KNOWN_REDIRECT, 0, 0, 0, 0},
    {RVA_AI_CANDIDATE_READ_C, KNOWN_REDIRECT, 0, 0, 0, 0},
    {RVA_AI_CANDIDATE_READ_D, KNOWN_REDIRECT, 0, 0, 0, 0},
    {RVA_LOAD_COMMANDER_RITUALS_BOUND, KNOWN_LIMIT, 0, 0, 0, 0},
    {RVA_LOAD_COMMANDER_RITUALS_BOUND + 8, KNOWN_REDIRECT, 0, 0, 0, 0},
    {RVA_SAVE_COMMANDER_RITUALS_BOUND + 4, KNOWN_SAVE, 20, 0, 0, 0},
    {RVA_NET_GET_RITUALS_BOUND + 8, KNOWN_NET_GET, 13, 0, 0, 0},
    {RVA_LEVEL_RITUALS_LEARN_BOUND + 4, KNOWN_APPEND, 26, 0, 22, 0},
    {RVA_LEVEL_RITUALS_LEARN_BOUND_B + 4, KNOWN_APPEND, 26, 0, 22, 0},
    {RVA_LEVEL_RITUALS_LEARN_BOUND_C + 4, KNOWN_APPEND, 9, KNOWN_IN_RECORD, 20, 0},
    {RVA_LEVEL_RITUALS_NEXTTOO_BOUND + 4, KNOWN_APPEND, 8, KNOWN_IN_RECORD, 20, 0},
    {RVA_START_RITUALS_LEARN_BOUND + 4, KNOWN_APPEND, 13, KNOWN_IN_RECORD, 24, 0},
    {RVA_START_RITUALS_LEARN_BOUND_B + 4, KNOWN_APPEND, 11, KNOWN_IN_RECORD, 24, 0},
    {RVA_START_RITUALS_LEARN_BOUND_C + 4, KNOWN_APPEND, 13, KNOWN_IN_RECORD, 23, 0},
    {RVA_START_RITUALS_NEXTTOO_BOUND + 4, KNOWN_APPEND, 13, KNOWN_IN_RECORD, 23, 0},
    {RVA_GAINRIT_INLINE_BOUND + 4, KNOWN_APPEND, 10, KNOWN_AT_LAST, 9, 0},
    {RVA_LEVEL_RITUALS_LEARN_STORE + 8, KNOWN_GUARD, 26, 0, 0, 0},
    {RVA_LEVEL_RITUALS_LEARN_STORE_C + 8, KNOWN_GUARD, 9, KNOWN_AT_LAST, 0, 0},
    {RVA_LEVEL_RITUALS_NEXTTOO_STORE + 8, KNOWN_GUARD, 8, KNOWN_IN_RECORD, 0, 0},
    {RVA_START_RITUALS_LEARN_STORE + 8, KNOWN_GUARD, 13, KNOWN_IN_RECORD, 0, 0},
    {RVA_START_RITUALS_LEARN_STORE_B + 8, KNOWN_GUARD, 11, KNOWN_IN_RECORD, 0, 0},
    {RVA_START_RITUALS_LEARN_STORE_C + 8, KNOWN_GUARD, 13, KNOWN_IN_RECORD, 0, 0},
    {RVA_START_RITUALS_NEXTTOO_STORE + 8, KNOWN_GUARD, 13, KNOWN_IN_RECORD, 0, 0},
    {RVA_GAINRIT_INLINE_STORE + 8, KNOWN_GUARD, 10, KNOWN_AT_LAST, 0, 0},
    {RVA_COMMANDER_FORGET_RITUAL, KNOWN_FORGET, 0, 0, 0, 0},
};
#define KNOWN_SITE_COUNT (int)(sizeof KNOWN_SITES / sizeof KNOWN_SITES[0])
#define KNOWN_PATCH_COUNT KNOWN_SITE_COUNT
#define KNOWN_LIST_FLAGS_AT 0x1a0

typedef int (*KnownFileWriteFn)(const void *bytes, size_t size, size_t count, void *file);
static KnownFileWriteFn knownFileWrite;
static KnownFileWriteFn knownSaveWrite(void) { return (KnownFileWriteFn)(void *)blTarget(GAME_PTR(RVA_SAVE_COMMANDER_RITUALS_BOUND - 0x14)); }

static void knownRitualSiteRun(MacSiteContext *c, const MacSite *s) {
    const KnownSite *site = &KNOWN_SITES[s->arg];
    c->resume = (uint64_t)(uintptr_t)s->back;
    uint64_t first = (uint64_t)(uintptr_t)GAME_PTR(RVA_COMMANDER_KNOWN_RITUALS);
    if (site->kind == KNOWN_REDIRECT) {
        MacMemOp op;
        if (!macDecodeMemOp(c, s->word, &op)) return;
        uint64_t offset = op.address - first;
        int inTail = offset % COMMANDER_SIZE >= COMMANDER_KNOWN_RITUALS_MAX * 2;
        macDoMemOp(c, &op, (unsigned char *)(uintptr_t)op.address + (inTail ? knownRitualsShift() : 0));
        return;
    }
    short *tail = (short *)(knownRitualTails + (c->x[site->list] + (uint64_t)(int64_t)site->less - first));
    int value = (int)(int32_t)c->x[site->value], i = 0;
    switch (site->kind) {
    case KNOWN_FIND:
        for (; i < KNOWN_RITUALS_TAIL && tail[i] > 0; i++)
            if (tail[i] == value) {
                c->resume = (uint64_t)(uintptr_t)s->exits;
                return;
            }
        return;
    case KNOWN_FLAGS:
        for (; i < KNOWN_RITUALS_TAIL && tail[i] > 0; i++) {
            uint64_t flags;
            memcpy(&flags, (const void *)(uintptr_t)(c->x[16] + (uint64_t)tail[i] * c->x[15] + KNOWN_LIST_FLAGS_AT), 8);
            c->x[17] |= flags;
        }
        return;
    case KNOWN_COUNT:
        while (i < KNOWN_RITUALS_TAIL && tail[i] > 0) i++;
        c->x[21] += (uint64_t)i;
        return;
    case KNOWN_SAVE: {
        KnownFileWriteFn write = knownFileWrite ? knownFileWrite : knownSaveWrite();
        for (; i < KNOWN_RITUALS_TAIL && tail[i]; i++) {
            write(&tail[i], 1, 2, (void *)(uintptr_t)c->x[19]);
            *(long long *)GAME_PTR(RVA_FILE_BYTES_WRITTEN) += 2;
        }
        return;
    }
    case KNOWN_APPEND:
        while (i < KNOWN_RITUALS_TAIL && tail[i] > 0) i++;
        if (i == KNOWN_RITUALS_TAIL) return;
        tail[i] = (short)value;
        if (i + 1 < KNOWN_RITUALS_TAIL) tail[i + 1] = 0;
        return;
    case KNOWN_NET_GET:
    case KNOWN_GUARD: tail[0] = 0; return;
    }
}

static int (*knownPatchWrite)(void *address, const void *bytes, size_t size) = writeGameCode;

#define KNOWN_SITE_WORDS 14
static int knownSiteCode(uint32_t code[KNOWN_SITE_WORDS], const KnownSite *row, uint32_t live, const unsigned char *at, uint64_t foundTarget,
                         const unsigned char *spot, const unsigned char *shared, int index) {
    uint64_t target;
    if ((live & 0xff000010u) != 0x54000000u || !a64CondTarget(live, (uint64_t)(uintptr_t)at, &target)) return 0;
    const unsigned char *to = (const unsigned char *)(uintptr_t)target;
    int guard = row->kind == KNOWN_GUARD;
    code[0] = 0x54000000u | 2u << 5 | ((live & 15) ^ (guard ? 0 : 1));
    code[1] = macBranchTo(spot + 4, guard ? at + 4 : to);
    macSiteCode(code + 2, spot + 8, shared, guard ? to - 4 : at, index);
    if (row->kind != KNOWN_FIND) return 10;
    code[10] = code[6], code[11] = code[7];
    code[12] = macBranchTo(spot + 48, (const unsigned char *)(uintptr_t)foundTarget), code[13] = 0xd503201fu;
    return KNOWN_SITE_WORDS;
}

static const char *prepareKnownSite(int i, KnownRitualPatch *p) {
    const KnownSite *row = &KNOWN_SITES[i];
    unsigned char *at = GAME_PTR(row->rva);
    uint32_t live = gameWordMac(at), ours, code[KNOWN_SITE_WORDS];
    p->rva = row->rva, p->size = 4;
    if (row->kind == KNOWN_LIMIT) {
        if ((live & 0xfffffc1fu) != (0xf100001fu | (COMMANDER_KNOWN_RITUALS_MAX - 1) << 10)) return "unexpected_instruction";
        ours = (live & ~(0xfffu << 10)) | (KNOWN_RITUALS_WIDE - 1) << 10;
    } else if (row->kind == KNOWN_FORGET) {
        unsigned char *port = newTrampoline((void *)commanderForgetRitualPort);
        if (!port) return "no_padding";
        ours = macBranchTo(at, port);
    } else {
        uint64_t found = 0;
        if (macSiteCount >= MAC_SITE_MAX) return "too_many_sites";
        if (row->kind == KNOWN_SAVE && !knownSaveWrite()) return "unexpected_instruction";
        if (row->found && !a64CondTarget(gameWordMac(at - row->found), (uint64_t)(uintptr_t)(at - row->found), &found)) return "unexpected_instruction";
        int words = row->kind == KNOWN_REDIRECT ? 8 : row->kind == KNOWN_FIND ? KNOWN_SITE_WORDS : 10;
        unsigned char *spot = takePadding((size_t)words * 4);
        if (!spot) return "no_padding";
        unsigned char *entry = spot + (words == 8 ? 0 : 8);
        if (row->kind != KNOWN_REDIRECT) {
            if (!knownSiteCode(code, row, live, at, found, spot, macSiteShared, macSiteCount)) return "unexpected_instruction";
        } else if (macSiteDecodes(live, MAC_SITE_SQUARE_ARRAY)) macSiteCode(code, spot, macSiteShared, at, macSiteCount);
        else return "unexpected_instruction";
        if (!knownPatchWrite(spot, code, (size_t)words * 4)) return "code_unwritable";
        macSites[macSiteCount++] = (MacSite){at, live, entry + 16, spot + 40, MAC_SITE_KNOWN_RITUALS, 0, i};
        ours = macBranchTo(at, spot);
    }
    putCodeWord(p->game, live), putCodeWord(p->ours, ours);
    return NULL;
}

static const char *buildKnownRitualPatches(KnownRitualPatch *patches) {
    const char *reason = makeMacSiteShared();
    for (int i = 0; !reason && i < KNOWN_SITE_COUNT; i++) reason = prepareKnownSite(i, &patches[i]);
    return reason;
}
#endif

static KnownRitualPatch knownRitualPatches[KNOWN_PATCH_COUNT];

static const char *prepareKnownRituals(void) {
    size_t size = (size_t)COMMANDER_TABLE_MAX * COMMANDER_SIZE;
#ifdef __APPLE__
    if (!knownRitualTails) knownRitualTails = calloc(1, size);
#else
    if (!knownRitualTails) knownRitualTails = allocNearImage(size);
#endif
    return knownRitualTails ? buildKnownRitualPatches(knownRitualPatches) : "no_memory";
}

static const char *writeKnownRitualSites(void) {
    for (int i = 0; i < KNOWN_PATCH_COUNT; i++) {
        const KnownRitualPatch *p = &knownRitualPatches[i];
        if (knownPatchWrite(GAME_PTR(p->rva), p->ours, (size_t)p->size)) continue;
        while (i-- > 0) knownPatchWrite(GAME_PTR(knownRitualPatches[i].rva), knownRitualPatches[i].game, (size_t)knownRitualPatches[i].size);
        return "code_unwritable";
    }
    return NULL;
}

static int installItemSlotNet(void);
static int (*knownNetInstall)(void) = installItemSlotNet;

static void knownRitualsInit(void) {
    int claimed = 0;
    for (int i = 0; gameCodeMatches && i < KNOWN_SITE_COUNT; i++) {
#ifdef __APPLE__
        int size = 4;
#else
        int size = knownRunSize(&KNOWN_SITES[i], gameBase + KNOWN_SITES[i].rva);
#endif
        claimed += size && claimGameCode(KNOWN_SITES[i].rva, (unsigned)size, "known_rituals");
    }
    const char *reason = !gameCodeMatches ? "game_code_differs" : claimed < KNOWN_SITE_COUNT ? "sites_not_claimed" : prepareKnownRituals();
    if (!reason && !knownNetInstall()) reason = "unit_records";
    if (!reason) reason = writeKnownRitualSites();
    knownRitualsWide = !reason;
    if (reason) writeLogError("known_rituals_refused", "reason=%s max=%d", reason, knownRitualsMax());
    writeResultLog(!reason, "known_rituals_installed", "max=%d sites=%d of %d", knownRitualsMax(), claimed, KNOWN_SITE_COUNT);
}
