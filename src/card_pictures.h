// ---- A mod's large pictures fitted to the screens that draw them ----------------------------------------------------
#pragma once

#define UNIT_CARD_PICTURE_SIZE   45.0f
#define UNIT_CARD_PICTURE_WIDTH  140
#define UNIT_CARD_PICTURE_HEIGHT 72
#define MONSTER_PICTURE_SIDE     64
#define ITEM_PICTURE_SIDE        40

int fanpatchHookCreate(void *target, void *detour, void **original);
static int redirectBattleCall(unsigned int rva, unsigned int targetRva, void *hook, const char *label);

typedef struct { short w, h; } PictureFigure;
typedef struct { size_t at; short w, h; } NotedSize;
static PictureFigure monsterFigures[SPRITES_PER_KIND], itemFigures[SPRITES_PER_KIND];
static struct {
    NotedSize *held;
    int count, capacity;
    int (*nextLayoutPass)(int window, float x, float y);
} cardPictures;

static const char *modPictureFile(int kind, int sprite) {
    const int *replaced = ((int *const *)GAME_PTR(RVA_SPRITE_REPLACED))[kind];
    return replaced && replaced[sprite] >= 0 ? ((const char *const *)GAME_PTR(RVA_EXTERNAL_IMAGE_PATHS))[replaced[sprite]] : NULL;
}

static int isFigurePixel(const char *path, int x, int y) {
    int r = 0, g = 0, b = 0, a = 0;
    return GAME_FN(int (*)(const char *, int, int, int *, int *, int *, int *, int), RVA_IMAGE_CACHE_SAMPLE)(path, x, y, &r, &g, &b, &a, 0) == 1 && a && (r | g | b);
}
static int (*figurePixelAt)(const char *path, int x, int y) = isFigurePixel;

static void modPictureFigure(const char *path, int wide, int high, int centred, int *w, int *h) {
    int top = high - 1, low = 0, edge = 0, found = 0;
    *w = wide, *h = high;
    for (; top >= 0 && !found; top -= !found)
        for (int x = 0; x < wide && !found; x++) found = figurePixelAt(path, x, top);
    if (!found) return;
    for (found = 0; 2 * edge < wide - 1 && !found; edge += !found)
        for (int y = 0; y <= top && !found; y++) found = figurePixelAt(path, edge, y) || figurePixelAt(path, wide - 1 - edge, y);
    for (found = 0; centred && low < high - 1 - top && !found; low += !found)
        for (int x = 0; x < wide && !found; x++) found = figurePixelAt(path, x, low);
    *w = wide - 2 * edge, *h = centred ? high - 2 * low : top + 1;
}

static void gamePictureFigure(int kind, int sprite, int *w, int *h) {
    *w = *h = 0;
    GAME_FN(int (*)(int, int, int), RVA_LOAD_SPRITE)(kind, sprite, 4);
    size_t at = (size_t)kind * SPRITES_PER_KIND + (size_t)sprite;
    int wide = ((const short *)GAME_PTR(RVA_SPRITE_WIDTHS))[at], high = ((const short *)GAME_PTR(RVA_SPRITE_HEIGHTS))[at];
    const char *path = modPictureFile(kind, sprite);
    if (path) modPictureFigure(path, wide, high, kind == SPRITE_KIND_ITEM, w, h);
    else GAME_FN(void (*)(int, int, int *, int *), RVA_SPRITE_FIGURE_SIZE)(kind, sprite, w, h);
    if (*w < 1 || *w > wide) *w = wide;
    if (*h < 1 || *h > high) *h = high;
}
static void (*pictureFigureOf)(int kind, int sprite, int *w, int *h) = gamePictureFigure;

static PictureFigure pictureFigure(int kind, int sprite) {
    PictureFigure *f = &(kind == SPRITE_KIND_ITEM ? itemFigures : monsterFigures)[sprite];
    if (!f->w) {
        int w, h;
        pictureFigureOf(kind, sprite, &w, &h);
        *f = (PictureFigure){(short)w, (short)h};
    }
    return *f;
}

static int listFigureWidth(int sprite) {
    int w, h;
    pictureFigureOf(SPRITE_KIND_MONSTER, sprite, &w, &h);
    int side = w > h ? w : h;
    if (side <= MONSTER_PICTURE_SIDE || !modPictureFile(SPRITE_KIND_MONSTER, sprite)) return w;
    w = (w * MONSTER_PICTURE_SIDE + side - 1) / side;
    return w < 1 ? 1 : w;
}

static void cardPicturesBeforePass(void) {
    memset(monsterFigures, 0, sizeof monsterFigures);
    memset(itemFigures, 0, sizeof itemFigures);
}

static void fitPictureSize(int kind, int sprite, float roomW, float roomH) {
    if ((kind != SPRITE_KIND_MONSTER && kind != SPRITE_KIND_ITEM) || sprite < 0 || sprite >= SPRITES_PER_KIND || !modPictureFile(kind, sprite)) return;
    size_t at = (size_t)kind * SPRITES_PER_KIND + (size_t)sprite;
    short *w = (short *)GAME_PTR(RVA_SPRITE_WIDTHS) + at, *h = (short *)GAME_PTR(RVA_SPRITE_HEIGHTS) + at;
    if (*w <= 0 || *h <= 0) return;
    if ((float)*w <= roomW && (float)*h <= roomH) return;
    PictureFigure f = pictureFigure(kind, sprite);
    float scale = roomW / (float)f.w < roomH / (float)f.h ? roomW / (float)f.w : roomH / (float)f.h;
    if (scale >= 1) return;
    NotedSize full = {at, *w, *h};
    int i = 0;
    while (i < cardPictures.count && cardPictures.held[i].at != at) i++;
    if (i < cardPictures.count) full = cardPictures.held[i];
    else if (growList((void **)&cardPictures.held, &cardPictures.capacity, cardPictures.count + 1, sizeof *cardPictures.held)) cardPictures.held[cardPictures.count++] = full;
    else return;
    int width = (int)((float)full.w * scale + 0.5f), height = (int)((float)full.h * scale + 0.5f);
    if (width < *w) *w = (short)(width < 1 ? 1 : width);
    if (height < *h) *h = (short)(height < 1 ? 1 : height);
}

static void restorePictureSizes(void) {
    for (int i = 0; i < cardPictures.count; i++) {
        ((short *)GAME_PTR(RVA_SPRITE_WIDTHS))[cardPictures.held[i].at] = cardPictures.held[i].w;
        ((short *)GAME_PTR(RVA_SPRITE_HEIGHTS))[cardPictures.held[i].at] = cardPictures.held[i].h;
    }
    cardPictures.count = 0;
}

static void fitElementPicture(const unsigned char *e) {
    int type = *(const short *)(e + LAYOUT_ELEMENT_TYPE), kind = *(const short *)(e + LAYOUT_ELEMENT_SPRITE_KIND), sprite = *(const short *)(e + LAYOUT_ELEMENT_SPRITE);
    if (type == LAYOUT_TYPE_UNIT_PICTURE) {
        float divisor = *(const float *)(e + LAYOUT_ELEMENT_DIVISOR);
        float perUnit = (divisor < 1 ? 1 : divisor) / UNIT_CARD_PICTURE_SIZE;
        fitPictureSize(kind, sprite, UNIT_CARD_PICTURE_WIDTH * perUnit, UNIT_CARD_PICTURE_HEIGHT * perUnit);
    } else if (type == LAYOUT_TYPE_SPRITE || type == LAYOUT_TYPE_ICON_BUTTON) {
        float side = kind == SPRITE_KIND_ITEM ? ITEM_PICTURE_SIDE : MONSTER_PICTURE_SIDE;
        fitPictureSize(kind, sprite, side, side);
    }
}

static int fittedLayoutPass(int window, float x, float y) {
    int last = G32(RVA_LAYOUT_LAST);
    for (int i = 0; i <= last; i++) fitElementPicture(GAME_PTR(RVA_LAYOUT_TABLE) + (size_t)i * LAYOUT_STRIDE);
    int result = cardPictures.nextLayoutPass(window, x, y);
    restorePictureSizes();
    return result;
}

static int fittedTokenPicture(int kind, int sprite, int mode) {
    int slot = GAME_FN(int (*)(int, int, int), RVA_LOAD_SPRITE)(kind, sprite, mode);
    fitPictureSize(kind, sprite, MONSTER_PICTURE_SIDE, MONSTER_PICTURE_SIDE);
    return slot;
}
static int restoredTokenSlot(void) {
    restorePictureSizes();
    return GAME_FN(int (*)(void), RVA_GUI_ALLOC)();
}

static void cardPicturesInit(void) {
    void *pass = gameBase + RVA_LAYOUT_PASS;
    int layout = fanpatchHookCreate(pass, (void *)fittedLayoutPass, (void **)&cardPictures.nextLayoutPass) && fanpatchHookEnable(pass, 1);
    int calls = redirectBattleCall(RVA_MAP_TOKEN_PICTURE_SLOT_CALL, RVA_GUI_ALLOC, (void *)restoredTokenSlot, "map_token_picture_slot");
    if (calls) calls += redirectBattleCall(RVA_MAP_TOKEN_PICTURE_LOAD_CALL, RVA_LOAD_SPRITE, (void *)fittedTokenPicture, "map_token_picture_load");
    writeInstallLogFields("card_pictures_installed", layout + calls, 3, "layout=%d calls=%d", layout, calls);
}
