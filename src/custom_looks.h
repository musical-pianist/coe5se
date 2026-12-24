#pragma once

#define LOOK_NAME_SIZE      64
#define LOOK_PARTS_MAX      4
#define LOOK_SCRATCH_ROW    (VISUAL_FX_ROWS - LOOK_PARTS_MAX)
#define LOOK_NUMBER_BASE    0x40000000
#define LOOK_COUNT_MAX      2000
#define LOOK_PARTICLES_MAX  7680
#define LOOK_FLY_PARTICLES  65
#define LOOK_SPEED_MAX      500
#define LOOK_RISE_MAX       500
#define LOOK_LIFE_MIN       10
#define LOOK_LIFE_MAX       10000
#define LOOK_SIZE_MIN       10
#define LOOK_SIZE_MAX       1000
#define LOOK_COLOR_SMOKE_WORD "smoke"

#define LOOK_ROW_KIND       0xff
#define LOOK_ROW_SMOKE      0x1000
#define LOOK_ROW_NEXT       0x2000

enum { LOOK_WORD_COPY, LOOK_WORD_COUNT, LOOK_WORD_SPEED, LOOK_WORD_RISE, LOOK_WORD_LIFE, LOOK_WORD_SIZE, LOOK_WORD_COLOR, LOOK_WORD_SPR,
       LOOK_WORD_CLEAR, LOOK_WORD_SMOKE_COUNT, LOOK_WORD_SMOKE_SPEED, LOOK_WORD_SMOKE_RISE, LOOK_WORD_SMOKE_LIFE, LOOK_WORD_SMOKE_SIZE,
       LOOK_WORD_SMOKE_COLOR, LOOK_WORD_SMOKE_SPR, LOOK_WORDS };
#define LOOK_SMOKE_STEP (LOOK_WORD_SMOKE_COUNT - LOOK_WORD_COUNT)
static const char *const LOOK_BLOCK_WORDS[LOOK_WORDS] = {"copyvfx", "vfxparticles", "vfxspeed", "vfxrise", "vfxduration", "vfxsize", "vfxcolor",
                                                         "spr", "clearvfx", "vfxsmokeparticles", "vfxsmokespeed", "vfxsmokerise",
                                                         "vfxsmokeduration", "vfxsmokesize", "vfxsmokecolor", "vfxsmokespr"};

typedef struct {
    int flags, count;
    float speed, gravity, fade, rgb[3], alpha;
    int life, size;
    int run;
    int colored;
} LookPart;
typedef struct {
    LookPart part[LOOK_PARTS_MAX];
    int parts;
} LookShape;
typedef struct {
    char name[LOOK_NAME_SIZE], modName[MOD_NAME_MAX];
    int number;
    LookShape shape, copied;
    unsigned smokeSet;
    int row, changed;
} CustomLook;

static struct {
    CustomLook *looks;
    int count, capacity;
    int ready;
    CustomLook *game[LOOK_SCRATCH_ROW];
    int open, refused, look, row, mod;
    int level;
    unsigned file;
    char name[LOOK_NAME_SIZE], args[61];
    int selects, line;
    int waits;
    int lines, matched;
    CustomLook before;
} customLooks;

static const char *setLookPictures(CustomLook *k, int smoke, const char *args, int mod);
static const char *lookSprArtLine(int word, const char *args, int mod, int level);
static int lookRunUsable(int run);
static int installLookGameDraws(void);

static void refuseUnmatchedLook(void) {
    if (!customLooks.waits) return;
    customLooks.waits = 0, customLooks.refused = 1;
    refuseC5mLine("selectvfx", spellModName(customLooks.mod), "several_vfx", "line=%d text=%s needs=" MATCH_MOD_WORD, customLooks.line, customLooks.args);
}

static void finishLookBlock(void) {
    if (customLooks.open) refuseUnmatchedLook();
    customLooks.open = customLooks.refused = customLooks.waits = 0;
}

static void customLooksBeforePass(int level) {
    if (level != 2) return;
    customLooks.count = 0;
    for (int row = 0; row < LOOK_SCRATCH_ROW; row++) free(customLooks.game[row]), customLooks.game[row] = NULL;
    finishLookBlock();
}

static int visualFxEach(int kind) {
    switch (kind) {
    case 12: case 16: case 19: return 128;
    case 17: return 256;
    case 18: case 22: return 16;
    case 23: return 32;
    case 20: return 2;
    }
    return 1;
}

// ---- Finding a look ------------------------------------------------------------------------------

static const CustomLook *customLookOf(long long number) {
    if (number < LOOK_NUMBER_BASE) return NULL;
    for (int i = 0; i < customLooks.count; i++)
        if (customLooks.looks[i].number == number) return &customLooks.looks[i];
    return NULL;
}

static const CustomLook *changedGameLook(long long number) {
    const CustomLook *k = number > 0 && number < LOOK_SCRATCH_ROW ? customLooks.game[number] : NULL;
    return k && k->changed ? k : NULL;
}

static const CustomLook *drawnLookOf(long long number) { return number < LOOK_NUMBER_BASE ? changedGameLook(number) : customLookOf(number); }

static int customLookNamed(const char *modName, const char *name, int skip) {
    int other = -1;
    for (int i = customLooks.count - 1; i >= 0; i--) {
        if (i == skip || _stricmp(customLooks.looks[i].name, name)) continue;
        if (!strcmp(customLooks.looks[i].modName, modName)) return i;
        if (other < 0) other = i;
    }
    return other;
}

static int selectedLook(const char *mod, const char *name, const char *owner, const char **reason) {
    int found = -1, several = 0;
    for (int i = 0; i < customLooks.count; i++) {
        const CustomLook *k = &customLooks.looks[i];
        if (_stricmp(k->name, name) || (owner[0] && _stricmp(k->modName, owner))) continue;
        if (!strcmp(k->modName, mod)) return i;
        several = found >= 0, found = i;
    }
    if (found < 0 || several) *reason = found < 0 ? "unknown_vfx" : "several_vfx";
    return *reason ? -1 : found;
}

static const char *matchedModAway(const char *owner, const char *mod) {
    if (!owner[0]) return "-";
    return !modEnabledByName(owner) || settingSelectRank(owner) > settingSelectRank(mod) ? owner : "-";
}

static const unsigned char *lookRow(int row) { return GAME_PTR(RVA_VISUAL_FX_TABLE) + (size_t)row * VISUAL_FX_SIZE; }

static int isGameLook(long long row) {
    return row > 0 && row < LOOK_SCRATCH_ROW && (*(const int *)(lookRow((int)row) + VISUAL_FX_FLAGS) & LOOK_ROW_KIND) != 0;
}

static int gameLookNamed(const char *name) {
    for (int row = 1; row < LOOK_SCRATCH_ROW; row++) {
        const char *has = *(const char *const *)lookRow(row);
        if (isGameLook(row) && has && !_stricmp(has, name)) return row;
    }
    return -1;
}

static int lookNumberNamed(const char *modName, const char *name) {
    int i = customLookNamed(modName, name, -1);
    return i >= 0 ? customLooks.looks[i].number : gameLookNamed(name);
}

static int lookNumberFor(const char *modName, const char *name) {
    unsigned h = 2166136261u;
    for (const char *p = modName; *p; p++) h = (h ^ (unsigned char)tolower((unsigned char)*p)) * 16777619u;
    h = (h ^ '\n') * 16777619u;
    for (const char *p = name; *p; p++) h = (h ^ (unsigned char)tolower((unsigned char)*p)) * 16777619u;
    int number = LOOK_NUMBER_BASE | (int)(h & (LOOK_NUMBER_BASE - 1));
    while (customLookOf(number)) number = LOOK_NUMBER_BASE | ((number + 1) & (LOOK_NUMBER_BASE - 1));
    return number;
}

// ---- The block -----------------------------------------------------------------------------------

static void readGameLook(int row, LookShape *s) {
    memset(s, 0, sizeof *s);
    for (; s->parts < LOOK_PARTS_MAX && row < LOOK_SCRATCH_ROW; row++) {
        const unsigned char *r = lookRow(row);
        LookPart *p = &s->part[s->parts++];
        memcpy(&p->flags, r + VISUAL_FX_FLAGS, sizeof p->flags);
        memcpy(&p->count, r + VISUAL_FX_COUNT, sizeof p->count);
        memcpy(&p->speed, r + VISUAL_FX_SPEED, sizeof p->speed);
        memcpy(&p->gravity, r + VISUAL_FX_GRAVITY, sizeof p->gravity);
        memcpy(&p->fade, r + VISUAL_FX_FADE, sizeof p->fade);
        memcpy(p->rgb, r + VISUAL_FX_R, sizeof p->rgb);
        memcpy(&p->alpha, r + VISUAL_FX_ALPHA, sizeof p->alpha);
        p->size = 100;
        if (!(p->flags & LOOK_ROW_NEXT)) break;
    }
}

static double lookCost(const LookShape *s) {
    double cost = 0;
    for (int i = 0; i < s->parts; i++) {
        double side = s->part[i].size > 100 ? s->part[i].size / 100.0 : 1.0;
        cost += (double)s->part[i].count * visualFxEach(s->part[i].flags & LOOK_ROW_KIND) * side * side;
    }
    return cost;
}

static int readLookRgb(const char **p, long rgb[3]) {
    int good = 1;
    for (int i = 0; i < 3; i++) {
        char value[16], *end = NULL;
        skipSpaces(p);
        int n = readWord(p, value, sizeof value);
        rgb[i] = n > 0 && (size_t)n < sizeof value ? strtol(value, &end, 10) : -1;
        if (!end || *end || rgb[i] < 0 || rgb[i] > 255) good = 0;
    }
    skipSpaces(p);
    return good;
}

static int readLookSmoke(const char **p) {
    char part[16];
    skipSpaces(p);
    const char *after = *p;
    int len = readWord(&after, part, sizeof part);
    if (len <= 0 || (size_t)len >= sizeof part || strcmp(part, LOOK_COLOR_SMOKE_WORD)) return 0;
    *p = after;
    return 1;
}

static CustomLook *openGameLook(int row, const char **reason) {
    CustomLook *k = customLooks.game[row];
    if (k) return k;
    if (!installLookGameDraws()) return *reason = "not_available", NULL;
    if (!(k = calloc(1, sizeof *k))) return *reason = "out_of_memory", NULL;
    const char *name = *(const char *const *)lookRow(row);
    snprintf(k->name, sizeof k->name, "%s", name ? name : "");
    k->number = k->row = row;
    readGameLook(row, &k->copied);
    k->shape = k->copied;
    return customLooks.game[row] = k;
}

static CustomLook *openLook(void) {
    return customLooks.refused ? NULL : customLooks.row ? customLooks.game[customLooks.row] : &customLooks.looks[customLooks.look];
}

static void openLookBlock(const char *word, const char *args, int mod, int level, int make) {
    if (level != 2 && level != 4) return;
    if (level == 2) finishSpellBlock();
    finishLookBlock();
    customLooks.open = customLooks.refused = 1, customLooks.look = -1, customLooks.row = 0, customLooks.mod = mod, customLooks.file = modFileNow();
    customLooks.level = level;
    if (level == 4) return;
    clearParserCurrentRecords();
    char name[LOOK_NAME_SIZE] = "";
    const char *p = args;
    long long number = 0;
    int numbered = !make && *p != '"' && readSpellNumber(&p, &number);
    int length = numbered ? 1 : readSpellQuoted(&p, name, sizeof name);
    skipSpaces(&p);
    const char *reason = length <= 0 ? "no_name" : length >= LOOK_NAME_SIZE ? "name_too_long" : !make && !numbered && *p == '"' ? "use_matchmod" : !isLineEnd(p) ? "bad_value"
                       : !customLooks.ready ? "not_available" : numbered && !isGameLook(number) ? "unknown_vfx" : NULL;
    int at = reason || numbered ? -1 : make ? customLookNamed(spellModName(mod), name, -1) : selectedLook(spellModName(mod), name, "", &reason);
    customLooks.selects = !make, customLooks.line = G32(RVA_MOD_LINE), customLooks.lines = customLooks.matched = 0;
    snprintf(customLooks.name, sizeof customLooks.name, "%s", name);
    snprintf(customLooks.args, sizeof customLooks.args, "%.60s", args);
    if (reason && !strcmp(reason, "several_vfx")) {
        customLooks.refused = 0, customLooks.waits = 1;
        return;
    }
    if (reason && !strcmp(reason, "unknown_vfx") && !numbered && (number = gameLookNamed(name)) > 0) reason = NULL;
    CustomLook *k = !reason && number > 0 ? openGameLook((int)number, &reason) : NULL;
    if (!reason && make && (at < 0 || strcmp(customLooks.looks[at].modName, spellModName(mod)))) {
        at = customLooks.count;
        if (!growList((void **)&customLooks.looks, &customLooks.capacity, at + 1, sizeof customLooks.looks[0])) reason = "out_of_memory";
    }
    if (reason) {
        refuseC5mLine(word, spellModName(mod), reason, "line=%d text=%.60s max=%d", G32(RVA_MOD_LINE), args, LOOK_NAME_SIZE - 1);
        return;
    }
    if (!k) k = &customLooks.looks[at];
    if (make) {
        int own = at < customLooks.count ? k->number : lookNumberFor(spellModName(mod), name);
        memset(k, 0, sizeof *k);
        snprintf(k->name, sizeof k->name, "%s", name);
        snprintf(k->modName, sizeof k->modName, "%s", spellModName(mod));
        k->number = own;
        if (at == customLooks.count) customLooks.count++;
    }
    customLooks.refused = 0, customLooks.look = at, customLooks.row = k->row, customLooks.before = *k;
    writeLog("look_block_opened", "mod=%s word=%s name=%s number=%d line=%d", spellModName(mod), word, k->name, k->number, G32(RVA_MOD_LINE));
}

static void matchmodInLookBlock(const char *args, int mod) {
    int line = G32(RVA_MOD_LINE);
    if (!customLooks.selects) {
        refuseC5mLine(MATCH_MOD_WORD, spellModName(mod), "no_select", "line=%d name=%s", line, customLooks.name);
        return;
    }
    if (customLooks.refused) return;
    const char *p = args, *reason = matchPlaceProblem(customLooks.lines, customLooks.matched);
    char owner[MOD_NAME_MAX] = "";
    int length = reason ? 0 : readSpellQuoted(&p, owner, sizeof owner);
    if (!reason && (length <= 0 || (size_t)length >= sizeof owner || !isLineEnd(p))) reason = "bad_value";
    if (!reason && !customLooks.name[0]) reason = "unknown_vfx";
    int at = reason ? -1 : selectedLook(spellModName(mod), customLooks.name, owner, &reason);
    customLooks.matched = 1;
    if (reason) {
        if (!customLooks.waits) *openLook() = customLooks.before;
        customLooks.waits = 0, customLooks.refused = 1;
        refuseC5mLine(MATCH_MOD_WORD, spellModName(mod), reason, "line=%d name=%s text=%.60s cause=%s", line, customLooks.name, args,
                      strcmp(reason, "unknown_vfx") ? "-" : matchedModAway(owner, spellModName(mod)));
        return;
    }
    const CustomLook *k = &customLooks.looks[at];
    customLooks.waits = 0, customLooks.look = at, customLooks.row = 0, customLooks.before = *k;
    writeLog("look_block_opened", "mod=%s word=" MATCH_MOD_WORD " name=%s number=%d line=%d look_mod=%s", spellModName(mod), k->name, k->number, line, k->modName);
}
static void looseMatchmod(const char *args, int mod, int level) {
    if (level != 2) return;
    refuseC5mLine(MATCH_MOD_WORD, spellModName(mod), "no_select", "line=%d text=%.60s", G32(RVA_MOD_LINE), args);
}

static void newvfxLine(const char *args, int mod, int level) { openLookBlock("newvfx", args, mod, level, 1); }
static void selectvfxLine(const char *args, int mod, int level) { openLookBlock("selectvfx", args, mod, level, 0); }

static void readLookNow(int row, LookShape *s) {
    const CustomLook *k = changedGameLook(row);
    if (k) *s = k->shape;
    else readGameLook(row, s);
}

static const char *copyLookInto(CustomLook *k, const char *args) {
    const char *p = args;
    LookShape from;
    if (*p == '"') {
        char name[LOOK_NAME_SIZE];
        int length = readSpellQuoted(&p, name, sizeof name);
        if (length <= 0 || length >= LOOK_NAME_SIZE || !isLineEnd(p)) return "bad_value";
        int i = customLookNamed(k->row ? spellModName(customLooks.mod) : k->modName, name, customLooks.look), row = i < 0 ? gameLookNamed(name) : -1;
        if (i < 0 && row < 0) return "unknown_vfx";
        if (i >= 0) from = customLooks.looks[i].shape;
        else readLookNow(row, &from);
    } else {
        long long n;
        if (!readSpellNumber(&p, &n) || !isLineEnd(p)) return "bad_value";
        if (!isGameLook(n)) return "unknown_vfx";
        readLookNow((int)n, &from);
    }
    k->shape = from;
    if (!k->row) k->copied = from;
    k->smokeSet = 0;
    return NULL;
}

static const char *lookSmokeFormReason(int word, const char *args) {
    static const char *const USE[LOOK_WORDS] = {
        [LOOK_WORD_COUNT] = "use_vfxsmokeparticles", [LOOK_WORD_SPEED] = "use_vfxsmokespeed", [LOOK_WORD_RISE] = "use_vfxsmokerise",
        [LOOK_WORD_LIFE] = "use_vfxsmokeduration", [LOOK_WORD_SIZE] = "use_vfxsmokesize", [LOOK_WORD_COLOR] = "use_vfxsmokecolor",
        [LOOK_WORD_SPR] = "use_vfxsmokespr"};
    const char *p = args;
    return readLookSmoke(&p) ? USE[word] : NULL;
}

static const char *setLookParts(CustomLook *k, int word, int smoke, const char *args) {
    static const struct { int min, max; } RANGE[LOOK_WORDS] = {
        [LOOK_WORD_COUNT] = {0, LOOK_COUNT_MAX}, [LOOK_WORD_SPEED] = {0, LOOK_SPEED_MAX}, [LOOK_WORD_RISE] = {-LOOK_RISE_MAX, LOOK_RISE_MAX},
        [LOOK_WORD_LIFE] = {LOOK_LIFE_MIN, LOOK_LIFE_MAX}, [LOOK_WORD_SIZE] = {LOOK_SIZE_MIN, LOOK_SIZE_MAX}};
    const char *p = args;
    int hasSmoke = 0;
    long rgb[3] = {0, 0, 0};
    long long n = 0;
    if (word == LOOK_WORD_COLOR ? !readLookRgb(&p, rgb) : !readSpellNumber(&p, &n) || n < RANGE[word].min || n > RANGE[word].max) return "bad_value";
    if (!isLineEnd(p)) return "bad_value";
    LookShape s = k->shape;
    for (int i = 0; i < s.parts; i++) {
        LookPart *t = &s.part[i];
        int isSmoke = (t->flags & LOOK_ROW_SMOKE) != 0;
        hasSmoke |= isSmoke;
        if (smoke ? !isSmoke : isSmoke && (k->smokeSet >> word & 1)) continue;
        switch (word) {
        case LOOK_WORD_COUNT: t->count = (int)n; break;
        case LOOK_WORD_SPEED: t->speed = (float)n; break;
        case LOOK_WORD_RISE: t->gravity = (float)-n; break;
        case LOOK_WORD_LIFE: t->life = (int)n; break;
        case LOOK_WORD_SIZE: t->size = (int)n; break;
        default:
            for (int c = 0; c < 3; c++) t->rgb[c] = (float)rgb[c] / 255.0f;
            t->colored = 1;
        }
    }
    if (smoke && !hasSmoke) return "no_smoke";
    if (lookCost(&s) > LOOK_PARTICLES_MAX) return "too_many_particles";
    k->shape = s;
    if (smoke) k->smokeSet |= 1u << word;
    return NULL;
}

static void lookBlockLine(int word, const char *args, int mod) {
    const char *reason, *smokeForm = lookSmokeFormReason(word, args);
    int smoke = word >= LOOK_WORD_SMOKE_COUNT, plain = smoke ? word - LOOK_SMOKE_STEP : word;
    CustomLook *k = openLook();
    if (!k) reason = "no_vfx_block";
    else if (word == LOOK_WORD_COPY) reason = copyLookInto(k, args);
    else if (word == LOOK_WORD_CLEAR) {
        reason = isLineEnd(args) ? NULL : "bad_value";
        if (!reason) k->shape = k->copied, k->smokeSet = 0;
    } else if (!k->shape.parts) reason = "no_copyvfx";
    else if (smokeForm) reason = smokeForm;
    else if (plain == LOOK_WORD_SPR) reason = setLookPictures(k, smoke, args, mod);
    else reason = setLookParts(k, plain, smoke, args);
    if (!reason) k->changed = word != LOOK_WORD_CLEAR;
    if (reason && reason == smokeForm)
        refuseC5mLine(LOOK_BLOCK_WORDS[word], spellModName(mod), reason, "line=%d name=%s write=%s%.40s", G32(RVA_MOD_LINE), k->name,
                      LOOK_BLOCK_WORDS[word + LOOK_SMOKE_STEP], args + strspn(args, " \t") + sizeof LOOK_COLOR_SMOKE_WORD - 1);
    else if (reason)
        refuseC5mLine(LOOK_BLOCK_WORDS[word], spellModName(mod), reason, "line=%d name=%s text=%.60s", G32(RVA_MOD_LINE), k ? k->name : "-", args);
}

static void looseLookLine(int word, int mod, int level) {
    if (level != 2) return;
    refuseC5mLine(LOOK_BLOCK_WORDS[word], spellModName(mod), "no_vfx_block", "line=%d", G32(RVA_MOD_LINE));
}
static void looseCopyvfx(const char *args, int mod, int level) { (void)args; looseLookLine(LOOK_WORD_COPY, mod, level); }
static void looseVfxparticles(const char *args, int mod, int level) { (void)args; looseLookLine(LOOK_WORD_COUNT, mod, level); }
static void looseVfxspeed(const char *args, int mod, int level) { (void)args; looseLookLine(LOOK_WORD_SPEED, mod, level); }
static void looseVfxrise(const char *args, int mod, int level) { (void)args; looseLookLine(LOOK_WORD_RISE, mod, level); }
static void looseVfxduration(const char *args, int mod, int level) { (void)args; looseLookLine(LOOK_WORD_LIFE, mod, level); }
static void looseVfxsize(const char *args, int mod, int level) { (void)args; looseLookLine(LOOK_WORD_SIZE, mod, level); }
static void looseVfxsmokeparticles(const char *args, int mod, int level) { (void)args; looseLookLine(LOOK_WORD_SMOKE_COUNT, mod, level); }
static void looseVfxsmokespeed(const char *args, int mod, int level) { (void)args; looseLookLine(LOOK_WORD_SMOKE_SPEED, mod, level); }
static void looseVfxsmokerise(const char *args, int mod, int level) { (void)args; looseLookLine(LOOK_WORD_SMOKE_RISE, mod, level); }
static void looseVfxsmokeduration(const char *args, int mod, int level) { (void)args; looseLookLine(LOOK_WORD_SMOKE_LIFE, mod, level); }
static void looseVfxsmokesize(const char *args, int mod, int level) { (void)args; looseLookLine(LOOK_WORD_SMOKE_SIZE, mod, level); }
static void looseVfxsmokespr(const char *args, int mod, int level) { (void)args; looseLookLine(LOOK_WORD_SMOKE_SPR, mod, level); }
static void looseClearvfx(const char *args, int mod, int level) { (void)args; looseLookLine(LOOK_WORD_CLEAR, mod, level); }

static void vfxLine(const char *args, int mod, int level) { (void)args, (void)mod, (void)level; }

static const char *weaponLookLine(const char *word, const char *args, int mod) {
    static char rewritten[32];
    int weapon = G32(RVA_WEAPON_CURRENT), length = 1;
    const char *p = args;
    char name[LOOK_NAME_SIZE] = "";
    long long number = -1;
    if (*p == '"') length = readSpellQuoted(&p, name, sizeof name);
    else if (!readSpellNumber(&p, &number)) length = 0;
    const char *reason = length <= 0 || !isLineEnd(p) ? "bad_value" : length >= LOOK_NAME_SIZE ? "name_too_long" : weapon < 0 ? "no_weapon" : NULL;
    if (!reason && name[0]) number = lookNumberNamed(spellModName(mod), name);
    if (!reason && (name[0] ? number < 0 : !isGameLook(number))) reason = "unknown_vfx";
    if (reason) {
        refuseC5mLine(word, spellModName(mod), reason, "line=%d text=%.80s", G32(RVA_MOD_LINE), args);
        return NULL;
    }
    snprintf(rewritten, sizeof rewritten, "%s %d", *word == 'f' ? "flylook" : "look", (int)number);
    writeLog("look_named", "mod=%s word=%s name=%s weapon=%d number=%d line=%d", spellModName(mod), word, name, weapon, (int)number, G32(RVA_MOD_LINE));
    return rewritten;
}

static const char *customLookLineHook(const char *line, size_t len, int mod, int level) {
    if (level != 2 && level != 4) return line;
    if (customLooks.open && (customLooks.mod != mod || customLooks.level != level || customLooks.file != modFileNow())) finishLookBlock();
    const char *args = line + len;
    skipSpaces(&args);
    if (customLooks.open) {
        if (spellWordIs(line, len, MATCH_MOD_WORD)) {
            if (level == 2) matchmodInLookBlock(args, mod);
            return NULL;
        }
        for (int word = 0; word < LOOK_WORDS; word++) {
            if (!spellWordIs(line, len, LOOK_BLOCK_WORDS[word])) continue;
            customLooks.lines++;
            refuseUnmatchedLook();
            if (level == 4) return word == LOOK_WORD_SPR || word == LOOK_WORD_SMOKE_SPR ? lookSprArtLine(word, args, mod, level) : NULL;
            return lookBlockLine(word, args, mod), NULL;
        }
        finishLookBlock();
        if (isEndLine(line, len)) return NULL;
    }
    if (level != 2) return line;
    if (spellWordIs(line, len, "vfx")) return weaponLookLine("vfx", args, mod);
    if (spellWordIs(line, len, "flyvfx")) return weaponLookLine("flyvfx", args, mod);
    return line;
}

// ---- Drawing -------------------------------------------------------------------------------------

static float lookAlphaTravel(const LookPart *p) {
    int kind = p->flags & LOOK_ROW_KIND;
    float cap = p->flags & 0x10000 ? 0.5f : p->flags & 0x80000 ? 0.3f : p->flags & 0x100000 ? 0.22f : p->flags & 0x20000 ? 0.15f : 0.0f;
    float start = kind == 6 || kind == 8 || kind == 9 || kind == 15 || kind == 20 ? 1.0f : p->alpha;
    return cap > 0.0f ? cap + (cap > start ? cap - start : 0.0f) : start;
}
static float lookFadeFor(const LookPart *p) { return p->life ? lookAlphaTravel(p) * 1000.0f / (float)p->life : p->fade; }

static int lookPartLife(const LookPart *p) {
    if (p->life) return p->life;
    float ms = p->fade > 0.0f ? lookAlphaTravel(p) * 1000.0f / p->fade : (float)LOOK_LIFE_MAX;
    return ms < LOOK_LIFE_MIN ? LOOK_LIFE_MIN : ms > LOOK_LIFE_MAX ? LOOK_LIFE_MAX : (int)ms;
}

static int lookScratchFill(const CustomLook *k, int flight) {
    double cost = lookCost(&k->shape), most = LOOK_FLY_PARTICLES;
    if (k->row && lookCost(&k->copied) > most) most = lookCost(&k->copied);
    double keep = flight && cost > most ? most / cost : 1.0;
    unsigned char *rows = GAME_PTR(RVA_VISUAL_FX_TABLE) + (size_t)LOOK_SCRATCH_ROW * VISUAL_FX_SIZE, *last = NULL;
    int n = 0;
    for (int i = 0; i < k->shape.parts; i++) {
        const LookPart *p = &k->shape.part[i];
        if (p->count <= 0) continue;
        int count = (int)((double)p->count * keep), flags = p->flags | LOOK_ROW_NEXT;
        if (count < 1) count = 1;
        float fade = lookFadeFor(p);
        unsigned char *r = last = rows + (size_t)n++ * VISUAL_FX_SIZE;
        memcpy(r + VISUAL_FX_FLAGS, &flags, sizeof flags);
        memcpy(r + VISUAL_FX_COUNT, &count, sizeof count);
        memcpy(r + VISUAL_FX_SPEED, &p->speed, sizeof p->speed);
        memcpy(r + VISUAL_FX_GRAVITY, &p->gravity, sizeof p->gravity);
        memcpy(r + VISUAL_FX_FADE, &fade, sizeof fade);
        static const float OWN[3] = {1, 1, 1};
        memcpy(r + VISUAL_FX_R, !p->colored && lookRunUsable(p->run) ? OWN : p->rgb, sizeof p->rgb);
        memcpy(r + VISUAL_FX_ALPHA, &p->alpha, sizeof p->alpha);
    }
    if (!last) return 0;
    *(int *)(last + VISUAL_FX_FLAGS) &= ~LOOK_ROW_NEXT;
    return LOOK_SCRATCH_ROW;
}

static void lookScratchClear(void) {
    memset(GAME_PTR(RVA_VISUAL_FX_TABLE) + (size_t)LOOK_SCRATCH_ROW * VISUAL_FX_SIZE, 0, LOOK_PARTS_MAX * VISUAL_FX_SIZE);
}

static const LookPart *lookPartOf(const CustomLook *k, int smoke) {
    for (int i = 0; i < k->shape.parts; i++)
        if (((k->shape.part[i].flags & LOOK_ROW_SMOKE) != 0) == smoke) return &k->shape.part[i];
    return NULL;
}

static int lookPartSize(const CustomLook *k, int smoke) {
    const LookPart *p = lookPartOf(k, smoke);
    return p ? p->size : 100;
}

static int lookKindOf(int number) {
    const CustomLook *k = drawnLookOf(number);
    if (k) return k->shape.parts ? k->shape.part[0].flags & LOOK_ROW_KIND : 0;
    return number > 0 && number < VISUAL_FX_ROWS ? *(const int *)(lookRow(number) + VISUAL_FX_FLAGS) & LOOK_ROW_KIND : 0;
}

static int lookFliesAsPicture(int look);
static int lookFlyMode(int mode, int look) { return mode == 1 && look >= LOOK_NUMBER_BASE && !lookFliesAsPicture(look) ? 2 : mode; }

static int declinedLookLine(const char *line, size_t len, int mod, int level) {
    static int inBlock, blockMod = -1, blockLevel = -1;
    if (mod != blockMod || level != blockLevel) inBlock = 0;
    blockMod = mod, blockLevel = level;
    if (spellWordIs(line, len, "newvfx") || spellWordIs(line, len, "selectvfx")) return inBlock = 1, 0;
    if (inBlock && spellWordIs(line, len, MATCH_MOD_WORD)) return 0;
    for (int word = 0; inBlock && word < LOOK_WORDS; word++)
        if (spellWordIs(line, len, LOOK_BLOCK_WORDS[word])) return word == LOOK_WORD_SPR;
    return inBlock = 0;
}

static int customLookWordsInit(void) {
    return apiAddModCommand("newvfx", newvfxLine) + apiAddModCommand("selectvfx", selectvfxLine) + apiAddModCommand("copyvfx", looseCopyvfx) +
           apiAddModCommand("vfxparticles", looseVfxparticles) + apiAddModCommand("vfxspeed", looseVfxspeed) + apiAddModCommand("vfxrise", looseVfxrise) +
           apiAddModCommand("vfxduration", looseVfxduration) + apiAddModCommand("vfxsize", looseVfxsize) + apiAddModCommand("clearvfx", looseClearvfx) +
           apiAddModCommand("vfxsmokeparticles", looseVfxsmokeparticles) + apiAddModCommand("vfxsmokespeed", looseVfxsmokespeed) +
           apiAddModCommand("vfxsmokerise", looseVfxsmokerise) + apiAddModCommand("vfxsmokeduration", looseVfxsmokeduration) +
           apiAddModCommand("vfxsmokesize", looseVfxsmokesize) + apiAddModCommand("vfxsmokespr", looseVfxsmokespr) +
           apiAddModCommand("vfx", vfxLine) + apiAddModCommand("flyvfx", vfxLine) + apiAddModCommand("matchmod", looseMatchmod);
}
