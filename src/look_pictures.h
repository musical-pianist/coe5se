#pragma once
#include <sys/stat.h>

#define LOOK_FRAMES_MAX         SPRITE_PACK_PICTURES_MAX
#define LOOK_PICTURE_SIDE_MAX   1024
#define LOOK_PICTURES_MAX       (SPRITES_PER_KIND - BLAST_TRS_SPRITES)
#define LOOK_PARTICLE_PICTURED  0x4000
#define PARTICLE_FLAG_BLINK     0x2
#define PARTICLE_FLAG_BACK      0x80
#define PARTICLE_FLAG_FLICKER   0x100
#define SPRITE_MODE_TINTED      14
#define SPRITE_MODE_TINTED_GLOW 24
#define SPRITE_MODE_FLY         4
#define GL_QUADS_MODE           7

typedef struct {
    char path[MAX_PATH];
    int w, h;
    int registered;
    long long checked;
} LookPicture;
static LookPicture *lookPictures;
static int lookPictureCount, lookPictureCapacity;

typedef struct {
    int count, picture[LOOK_FRAMES_MAX];
} LookRun;
static LookRun *lookRuns;
static int lookRunCount, lookRunCapacity;

typedef struct {
    unsigned born;
    int life;
    float size;
    int run;
} LookParticle;
static LookParticle *lookParticles;
static int lookPicturesReady;
static int lookParticlesLive;

static int (*lookSpriteReplaceForTests)(int kind, int sprite, const char *path);
static unsigned lookClockForTests;
static unsigned lookClock(void) { return lookClockForTests ? lookClockForTests : (unsigned)terrainDumpNowMs(); }

// ---- Pictures ------------------------------------------------------------------------------------

static long long lookFileStamp(const char *path) {
    struct stat st;
    return stat(path, &st) ? 0 : (long long)st.st_mtime << 32 | (unsigned)st.st_size;
}

static int isWholePicture(const char *path) {
    if (!isWholePictureFile(path)) return 0;
    int w = 0, h = 0;
    unsigned char *rgba = scatterImageReadForTests ? scatterImageReadForTests(path, &w, &h, SPRITE_MODE_FLY)
                                                   : GAME_FN(unsigned char *(*)(const char *, int *, int *, int), RVA_IMAGE_READ)(path, &w, &h, SPRITE_MODE_FLY);
    if (rgba && scatterImageReadForTests) free(rgba);
    else if (rgba) GAME_FN(void (*)(void *), RVA_FREE)(rgba);
    return rgba && w > 0 && h > 0;
}

static int checkLookPicture(LookPicture *t) {
    int w = 0, h = 0;
    long long stamp = lookFileStamp(t->path);
    if (stamp && stamp == t->checked) return 1;
    t->checked = 0;
    if (!stamp || !readImageSize(t->path, &w, &h) || w > LOOK_PICTURE_SIDE_MAX || h > LOOK_PICTURE_SIDE_MAX || !isWholePicture(t->path)) return 0;
    t->checked = stamp, t->w = w, t->h = h, t->registered = 0;
    return 1;
}

static const char *addLookPicture(LookRun *run, const char *folder, const char *spec) {
    LookPicture fresh = {0};
    int w = 0, h = 0, i = 0;
    const char *reason = checkTerrainPicture(folder, spec, 0, fresh.path, sizeof fresh.path, &w, &h);
    if (!reason && (w > LOOK_PICTURE_SIDE_MAX || h > LOOK_PICTURE_SIDE_MAX)) reason = "picture_too_large";
    if (reason) return reason;
    while (i < lookPictureCount && strcmp(lookPictures[i].path, fresh.path)) i++;
    LookPicture *t = i < lookPictureCount ? &lookPictures[i] : &fresh;
    if (t->w != w || t->h != h) t->checked = 0;
    if (!checkLookPicture(t)) return "bad_picture";
    if (t == &fresh) {
        if (i >= LOOK_PICTURES_MAX) return "pictures_full";
        if (!growList((void **)&lookPictures, &lookPictureCapacity, i + 1, sizeof *lookPictures)) return "out_of_memory";
        lookPictures[lookPictureCount++] = fresh;
    }
    if (run->count >= LOOK_FRAMES_MAX) return "too_many_pictures";
    run->picture[run->count++] = i;
    return NULL;
}

static const char *addLookPictures(LookRun *run, const char *folder, const char *spec, char *what, size_t whatSize) {
    snprintf(what, whatSize, "%s", spec);
    if (!isScatterFolder(spec)) return addLookPicture(run, folder, spec);
    int count = 0;
    const char *reason = listScatterFolder(folder, spec, &count);
    for (int i = 0; i < count && !reason; i++) {
        char file[PLANE_ICON_SPEC_MAX + MAX_PATH + 2];
        writeScatterFolderFile(file, sizeof file, spec, i);
        if ((reason = addLookPicture(run, folder, file)) && strcmp(reason, "too_many_pictures")) snprintf(what, whatSize, "%s", file);
    }
    return reason;
}

static int lookRunFor(const LookRun *run) {
    for (int i = 0; i < lookRunCount; i++)
        if (!memcmp(&lookRuns[i], run, sizeof *run)) return i;
    if (!growList((void **)&lookRuns, &lookRunCapacity, lookRunCount + 1, sizeof *lookRuns)) return -1;
    lookRuns[lookRunCount] = *run;
    return lookRunCount++;
}

static int lookPictureSprite(int picture) {
    LookPicture *t = &lookPictures[picture];
    int sprite = BLAST_TRS_SPRITES + picture;
    if (t->registered < 0) return -1;
    int *const *replaced = (int *const *)GAME_PTR(RVA_SPRITE_REPLACED);
    const int *list = replaced[SPRITE_KIND_BLAST];
    int held = t->registered > 0 && list && list[sprite] >= 0;
    if (held && ((const short *)GAME_PTR(RVA_SPRITE_WIDTHS))[(size_t)SPRITE_KIND_BLAST * SPRITES_PER_KIND + (size_t)sprite] > 0) return sprite;
    if (!checkLookPicture(t)) {
        t->registered = -1;
        writeLogWarning("look_picture_registered", "ok=0 reason=bad_picture sprite=%d path=%s", sprite, t->path);
        return -1;
    }
    if (held && t->registered > 0) return sprite;
    int image;
    if (lookSpriteReplaceForTests) image = lookSpriteReplaceForTests(SPRITE_KIND_BLAST, sprite, t->path);
#ifndef __APPLE__
    else image = GAME_FN(int (*)(int, int, int, const char *), RVA_REPLACE_SPRITE)(SPRITE_KIND_BLAST, sprite, 0, t->path);
#else
    else image = GAME_FN(int (*)(int, int, const char *), RVA_REPLACE_SPRITE)(SPRITE_KIND_BLAST, sprite, t->path);
#endif
    list = replaced[SPRITE_KIND_BLAST];
    t->registered = image >= 0 && list && list[sprite] >= 0 ? 1 : -1;
    writeResultLog(t->registered > 0, "look_picture_registered", "ok=%d sprite=%d path=%s", t->registered > 0, sprite, t->path);
    return t->registered > 0 ? sprite : -1;
}

static int lookRunUsable(int run) {
    if (!run || !lookPicturesReady) return 0;
    for (int i = 0; i < lookRuns[run - 1].count; i++)
        if (lookPictureSprite(lookRuns[run - 1].picture[i]) < 0) return 0;
    return 1;
}

static int lookHasPictures(const CustomLook *k) {
    for (int i = 0; i < k->shape.parts; i++)
        if (k->shape.part[i].run) return 1;
    return 0;
}

static const LookPart *lookFlyPart(const CustomLook *k) {
    for (int i = 0; k && i < k->shape.parts; i++)
        if (k->shape.part[i].run) return &k->shape.part[i];
    return NULL;
}
static int lookFliesAsPicture(int look) { return lookPicturesReady && lookFlyPart(customLookOf(look)) != NULL; }

// ---- The word ------------------------------------------------------------------------------------

static void noteLookPictureProblem(int mod, const char *reason, const char *what) {
    char text[96];
    if (!strcmp(reason, "picture_too_large")) snprintf(text, sizeof text, "Picture over %d pixels a side: '%.50s'", LOOK_PICTURE_SIDE_MAX, what);
    else if (!strcmp(reason, "too_many_pictures")) snprintf(text, sizeof text, "More than %d pictures in a vfx: '%.50s'", LOOK_FRAMES_MAX, what);
    else if (!scatterProblemText(reason, what, text, sizeof text)) return;
    addPlaneProblem(0, spellModName(mod), (const char *)GAME_PTR(RVA_EVENT_FILE), G32(RVA_MOD_LINE), "%s", text);
}

static int readLookSpr(const char *args, char *spec, size_t size) {
    const char *p = args;
    skipSpaces(&p);
    return readSpellQuoted(&p, spec, size) > 0 && isLineEnd(p);
}

static const char *setLookPictures(CustomLook *k, int smoke, const char *args, int mod) {
    int hasSmoke = 0;
    char spec[PLANE_ICON_SPEC_MAX + 2] = "", what[PLANE_ICON_SPEC_MAX + MAX_PATH + 2];
    LookRun given = {0};
    if (!lookPicturesReady) return "not_available";
    const char *reason = readLookSpr(args, spec, sizeof spec) ? addLookPictures(&given, modFolder(mod), spec, what, sizeof what) : "bad_icon";
    if (reason) {
        noteLookPictureProblem(mod, reason, spec[0] ? what : args);
        return reason;
    }
    int run = lookRunFor(&given);
    if (run < 0) return "out_of_memory";
    LookShape s = k->shape;
    for (int i = 0; i < s.parts; i++) {
        LookPart *t = &s.part[i];
        int isSmoke = (t->flags & LOOK_ROW_SMOKE) != 0;
        hasSmoke |= isSmoke;
        if (smoke ? !isSmoke : isSmoke && (k->smokeSet >> LOOK_WORD_SPR & 1)) continue;
        t->run = run + 1;
    }
    if (smoke && !hasSmoke) return "no_smoke";
    k->shape = s;
    if (smoke) k->smokeSet |= 1u << LOOK_WORD_SPR;
    writeLog("look_pictures_set", "mod=%s name=%s part=%s frames=%d path=%s line=%d", spellModName(mod), k->name, smoke ? "smoke" : "all", given.count, spec,
             G32(RVA_MOD_LINE));
    return NULL;
}

static const char *lookSprArtLine(int word, const char *args, int mod, int level) {
    static char line[PLANE_ICON_SPEC_MAX + 16];
    char spec[PLANE_ICON_SPEC_MAX + 2] = "", what[PLANE_ICON_SPEC_MAX + MAX_PATH + 2];
    const char *reason = lookSmokeFormReason(word, args);
    if (!reason) reason = readLookSpr(args, spec, sizeof spec) ? handScatterPictures(modFolder(mod), spec, mod, level, what, sizeof what) : "bad_icon";
    if (reason) {
        refuseC5mLine(LOOK_BLOCK_WORDS[word], spellModName(mod), reason, "line=%d level=%d text=%.60s", G32(RVA_MOD_LINE), level, args);
        return NULL;
    }
    if (isScatterFolder(spec)) return NULL;
    snprintf(line, sizeof line, "spr \"%s\"", spec);
    return line;
}

// ---- Drawing -------------------------------------------------------------------------------------

static void lookPicturesMark(const CustomLook *k, const int *slots, int n) {
    unsigned char *particles = GAME_PTR(RVA_PARTICLES);
    const LookPart *part[2] = {lookPartOf(k, 0), lookPartOf(k, 1)};
    for (int i = 0; i < 2; i++)
        if (part[i] && !lookRunUsable(part[i]->run)) part[i] = NULL;
    if (!part[0] && !part[1]) return;
    if (!lookParticles && !(lookParticles = calloc(PARTICLES_MAX, sizeof *lookParticles))) return;
    unsigned now = lookClock();
    int life[2] = {part[0] ? lookPartLife(part[0]) : 0, part[1] ? lookPartLife(part[1]) : 0};
    for (int i = 0; i < n; i++) {
        unsigned char *p = particles + (size_t)slots[i] * PARTICLE_SIZE;
        unsigned short *flags = (unsigned short *)(p + PARTICLE_FLAGS);
        int smoke = *flags & PARTICLE_FLAG_SMOKE;
        if (*flags == 0xffff || !part[smoke]) continue;
        lookParticles[slots[i]] = (LookParticle){now, life[smoke], *(float *)(p + PARTICLE_SIZE_PX), part[smoke]->run - 1};
        *flags |= LOOK_PARTICLE_PICTURED;
        lookParticlesLive++;
    }
}

static void lookSpriteDrawGame(int kind, int sprite, int mode, float x, float y, float w, float h, float angle) {
#ifndef __APPLE__
    typedef void (*Draw)(int, int, int, float, float, float, float, float, float, float, float, float, float, float, float, float);
    GAME_FN(Draw, RVA_SPRITE_DRAW_ROTATED)(kind, sprite, mode, x, y, w, h, angle, 0, 0, 0, 1, 0, 0, 0, 1);
#else
    typedef void (*Draw)(int, int, int, float, float, float, float, float, float, float, float, float);
    GAME_FN(Draw, RVA_SPRITE_DRAW_ROTATED)(kind, sprite, mode, x, y, w, h, angle, 0, 1, 0, 1);
#endif
}
static void (*lookSpriteDraw)(int kind, int sprite, int mode, float x, float y, float w, float h, float angle) = lookSpriteDrawGame;
static void lookSetColorGame(float r, float g, float b, float a) { GL_IMPORT(void (*)(float, float, float, float), RVA_GL_COLOR4F)(r, g, b, a); }
static void (*lookSetColor)(float r, float g, float b, float a) = lookSetColorGame;

static int lookFrameAt(int count, unsigned age, int life, int again) {
    if (count < 2 || life < 1) return 0;
    if (again) age %= (unsigned)life;
    return age >= (unsigned)life ? count - 1 : (int)((unsigned long long)age * (unsigned)count / (unsigned)life);
}

static void lookPictureShape(const LookPicture *t, float *w, float *h) {
    int side = t->w > t->h ? t->w : t->h;
    *w = side ? (float)t->w / (float)side : 1.0f, *h = side ? (float)t->h / (float)side : 1.0f;
}

typedef struct {
    int sprite, glow;
    float x, y, w, h, rgba[4];
} LookQuad;
static int lookParticleQuad(int slot, unsigned now, LookQuad *q) {
    unsigned char *p = GAME_PTR(RVA_PARTICLES) + (size_t)slot * PARTICLE_SIZE;
    unsigned flags = *(const unsigned short *)(p + PARTICLE_FLAGS);
    const LookParticle *s = &lookParticles[slot];
    const LookRun *run = &lookRuns[s->run];
    if (flags & PARTICLE_FLAG_BLINK && !((now + 23u * (unsigned)slot) >> 8 & 1)) return 0;
    if (flags & PARTICLE_FLAG_FLICKER && ((now >> 4) + (unsigned)slot) * 2654435761u >> 30) return 0;
    int picture = run->picture[lookFrameAt(run->count, now - s->born, s->life, 0)], frames = run->count > 1;
    float size = frames ? s->size : *(const float *)(p + PARTICLE_SIZE_PX), w, h;
    q->sprite = lookPictureSprite(picture);
    if (q->sprite < 0) *(unsigned short *)(p + PARTICLE_FLAGS) = (unsigned short)(flags & ~(unsigned)LOOK_PARTICLE_PICTURED);
    if (q->sprite < 0 || size <= 0) return 0;
    lookPictureShape(&lookPictures[picture], &w, &h);
    q->glow = !(flags & PARTICLE_FLAG_SMOKE);
    q->x = *(const float *)(p + PARTICLE_X), q->y = *(const float *)(p + PARTICLE_Y), q->w = size * w, q->h = size * h;
    memcpy(q->rgba, p + PARTICLE_R, 3 * sizeof(float));
    q->rgba[3] = frames ? 1.0f : *(const float *)(p + PARTICLE_ALPHA);
    return 1;
}

static void *(*lookGlForTests)(uintptr_t rva);
#define LOOK_GL(type, rva) ((type)(lookGlForTests ? lookGlForTests(rva) : glImport(rva)))

static void lookQuadsGame(const LookQuad *quads, int n) {
    float sx = uiScaleX(), sy = uiScaleY();
    void (*corner)(float, float) = LOOK_GL(void (*)(float, float), RVA_FPS_GL_TEX_COORD2F_IAT);
    void (*point)(float, float, float) = LOOK_GL(void (*)(float, float, float), RVA_FPS_GL_VERTEX3F_IAT);
    int open = 0;
    for (int i = 0; i < n; i++) {
        const LookQuad *q = &quads[i];
        int same = i && q->sprite == q[-1].sprite && q->glow == q[-1].glow;
        if (!same && open) LOOK_GL(void (*)(void), RVA_FPS_GL_END_IAT)(), open = 0;
        if (same && !open) LOOK_GL(void (*)(unsigned), RVA_FPS_GL_BEGIN_IAT)(GL_QUADS_MODE), open = 1;
        lookSetColor(q->rgba[0], q->rgba[1], q->rgba[2], q->rgba[3]);
        if (!same) {
            lookSpriteDraw(SPRITE_KIND_BLAST, q->sprite, q->glow ? SPRITE_MODE_TINTED_GLOW : SPRITE_MODE_TINTED, q->x / sx, q->y / sy, q->w / sx, q->h / sy, 0);
            continue;
        }
        float x0 = q->x - q->w / 2, x1 = x0 + q->w, y0 = q->y - q->h / 2, y1 = y0 + q->h;
        corner(0, 0), point(x0, y0, 0), corner(1, 0), point(x1, y0, 0), corner(1, 1), point(x1, y1, 0), corner(0, 1), point(x0, y1, 0);
    }
    if (open) LOOK_GL(void (*)(void), RVA_FPS_GL_END_IAT)();
    lookSetColor(1, 1, 1, 1);
}
static void (*lookQuadsDraw)(const LookQuad *quads, int n) = lookQuadsGame;

static void drawParticlesWithPictures(void (*draw)(void *), void *arg) {
    static int *slots;
    static LookQuad *quads;
    static int slotRoom, quadRoom;
    if (!lookParticlesLive || !lookParticles) {
        draw(arg);
        return;
    }
    unsigned char *particles = GAME_PTR(RVA_PARTICLES);
    int last = G32(RVA_PARTICLES_LAST), n = 0;
    for (int i = 0; i <= last && i < PARTICLES_MAX; i++) {
        unsigned short *flags = (unsigned short *)(particles + (size_t)i * PARTICLE_SIZE + PARTICLE_FLAGS);
        if (*flags == 0xffff || !(*flags & LOOK_PARTICLE_PICTURED)) continue;
        if (!growList((void **)&slots, &slotRoom, n + 1, sizeof *slots) || !growList((void **)&quads, &quadRoom, n + 1, sizeof *quads)) break;
        *flags |= PARTICLE_FLAG_BACK;
        slots[n++] = i;
    }
    lookParticlesLive = n;
    draw(arg);
    unsigned now = lookClock();
    int count = 0;
    for (int glow = 0; glow < 2; glow++)
        for (int i = 0; i < n; i++) {
            unsigned short *flags = (unsigned short *)(particles + (size_t)slots[i] * PARTICLE_SIZE + PARTICLE_FLAGS);
            if (!glow) *flags &= (unsigned short)~PARTICLE_FLAG_BACK;
            if ((*flags & PARTICLE_FLAG_SMOKE ? 0 : 1) == glow && lookParticleQuad(slots[i], now, &quads[count])) count++;
        }
    if (count) lookQuadsDraw(quads, count);
}

static void drawLookFlySprite(int kind, int sprite, int mode, float x, float y, float w, float h, float angle) {
    if (kind != SPRITE_KIND_BLAST || sprite < LOOK_NUMBER_BASE) {
        lookSpriteDraw(kind, sprite, mode, x, y, w, h, angle);
        return;
    }
    const LookPart *p = lookFlyPart(customLookOf(sprite));
    if (!p || !lookRunUsable(p->run)) return;
    const LookRun *run = &lookRuns[p->run - 1];
    int picture = run->picture[lookFrameAt(run->count, lookClock(), lookPartLife(p), 1)];
    float pw, ph;
    lookPictureShape(&lookPictures[picture], &pw, &ph);
    if (p->colored) lookSetColor(p->rgb[0], p->rgb[1], p->rgb[2], 1);
    else lookSetColor(1, 1, 1, 1);
    lookSpriteDraw(kind, lookPictureSprite(picture), SPRITE_MODE_TINTED, x, y, w * pw, h * ph, angle);
    lookSetColor(1, 1, 1, 1);
}

// ---- The game's side -----------------------------------------------------------------------------

// @platform-split look_pictures: Windows' particle draw takes the layer third and its call may already be the graphics module's, so the hook goes on to whatever stood there; Mac's takes the layer first
#ifndef __APPLE__
typedef void (*ParticlesDrawFn)(uintptr_t a, uintptr_t b, int layer);
typedef struct {
    uintptr_t a, b;
    int layer;
} ParticlesDrawCall;
static ParticlesDrawFn nextParticlesDraw;
static void gameParticlesDraw(void *arg) {
    const ParticlesDrawCall *c = arg;
    nextParticlesDraw(c->a, c->b, c->layer);
}
static void lookParticlesHook(uintptr_t a, uintptr_t b, int layer) {
    ParticlesDrawCall call = {a, b, layer};
    drawParticlesWithPictures(gameParticlesDraw, &call);
}
static void lookFlySpriteHook(int kind, int sprite, int mode, float x, float y, float w, float h, float angle) {
    drawLookFlySprite(kind, sprite, mode, x, y, w, h, angle);
}

static int installLookParticlesCall(void) {
    unsigned char *site = gameBase + RVA_FPS_SCENE_PARTICLES_CALL_D;
    int rel;
    memcpy(&rel, site + 1, 4);
    unsigned char *target = site + 5 + rel;
    size_t image = ((const IMAGE_NT_HEADERS *)(gameBase + ((const IMAGE_DOS_HEADER *)gameBase)->e_lfanew))->OptionalHeader.SizeOfImage;
    int inGame = target >= gameBase && target < gameBase + image;
    if (site[0] != 0xe8 || (inGame && target != gameBase + RVA_PARTICLES_DRAW)) {
        writeLog("hook_skipped", "site=look_particles reason=not_the_expected_call address=%p", (void *)site);
        return 0;
    }
    unsigned char *stub = allocNear(gameBase + RVA_TEXT_SECTION), code[0x20];
    size_t size = stub ? buildRedirectCallStub(code, stub, (void *)lookParticlesHook, NULL) : 0;
    nextParticlesDraw = (ParticlesDrawFn)target;
    rel = stub ? (int)(stub - (site + 5)) : 0;
    if (stub) memcpy(stub, code, size), makePagesReadExecute(stub, 0x1000);
    if (stub && writeGameCode(site + 1, &rel, 4)) return 1;
    writeLog("hook_skipped", "site=look_particles reason=%s", stub ? "code_unwritable" : "no_near_page");
    return 0;
}
#else
static void gameParticlesDraw(void *arg) { GAME_FN(void (*)(int), RVA_PARTICLES_DRAW)(*(const int *)arg); }
static void lookParticlesHook(int layer) { drawParticlesWithPictures(gameParticlesDraw, &layer); }
static void lookFlySpriteHook(int kind, int sprite, int mode, float x, float y, float w, float h, float angle) {
    drawLookFlySprite(kind, sprite, mode, x, y, w, h, angle);
}
static int installLookParticlesCall(void) {
    return pointCustomPlaneCall(RVA_FPS_SCENE_PARTICLES_CALL_D, RVA_PARTICLES_DRAW, (void *)lookParticlesHook, "look_particles");
}
#endif

static void lookPicturesInit(void) {
    int particles = customLooks.ready ? installLookParticlesCall() : 0;
    int flight = particles ? pointCustomPlaneCall(RVA_FLY_SPRITE_DRAW_CALL, RVA_SPRITE_DRAW_ROTATED, (void *)lookFlySpriteHook, "look_fly_sprite") : 0;
    lookPicturesReady = particles && flight;
    writeResultLog(lookPicturesReady, "look_pictures_installed", "particles=%d of 1 flight=%d of 1", particles, flight);
}
