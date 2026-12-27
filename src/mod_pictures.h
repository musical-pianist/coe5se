#pragma once

#define MOD_PICTURE_PATH_SIZE 2500
#define MOD_PICTURE_SIDE_MAX  30000
#define NO_PICTURE_FILE       "no_picture.tga"
#define NO_PICTURE_SIDE       32
#define STAND_IN_SIDE_MAX     256

static struct {
    int (*fileExists)(const char *path);
    int (*sizeRead)(const char *path, int *w, int *h);
    unsigned long long *good;
    int goodCount, goodSlots;
    int firstLost;
} modPictures = {.firstLost = -1};
static int (*modPictureReplaceForTests)(int kind, int sprite, const char *path);

// ---- Good files -------------------------------------------------------------------------------------
static unsigned long long modPictureKey(const char *path, long long stamp) {
    unsigned long long h = 14695981039346656037ull;
    for (const unsigned char *c = (const unsigned char *)path; *c; c++) h = (h ^ *c) * 1099511628211ull;
    for (int i = 0; i < 8; i++) h = (h ^ (stamp >> 8 * i & 0xff)) * 1099511628211ull;
    return h ? h : 1;
}

static unsigned long long *modPicturePlace(unsigned long long *slots, int count, unsigned long long key) {
    unsigned i = (unsigned)(key & (unsigned)(count - 1));
    while (slots[i] && slots[i] != key) i = (i + 1) & (unsigned)(count - 1);
    return &slots[i];
}

static int isGoodModPicture(unsigned long long key) { return modPictures.goodSlots && *modPicturePlace(modPictures.good, modPictures.goodSlots, key); }

static void noteGoodModPicture(unsigned long long key) {
    if (2 * (modPictures.goodCount + 1) > modPictures.goodSlots) {
        int slots = modPictures.goodSlots ? 2 * modPictures.goodSlots : 1024;
        unsigned long long *grown = calloc((size_t)slots, sizeof *grown);
        if (!grown) return;
        for (int i = 0; i < modPictures.goodSlots; i++)
            if (modPictures.good[i]) *modPicturePlace(grown, slots, modPictures.good[i]) = modPictures.good[i];
        free(modPictures.good);
        modPictures.good = grown, modPictures.goodSlots = slots;
    }
    *modPicturePlace(modPictures.good, modPictures.goodSlots, key) = key;
    modPictures.goodCount++;
}

// ---- Reading a file ------------------------------------------------------------------------------------
static int isWholePng(const unsigned char *file, size_t size) {
    for (size_t at = 8; at + 12 <= size;) {
        size_t n = (size_t)file[at] << 24 | (size_t)file[at + 1] << 16 | (size_t)file[at + 2] << 8 | file[at + 3];
        if (n > size - at - 12) return 0;
        if (!memcmp(file + at + 4, "IEND", 4)) return 1;
        at += 12 + n;
    }
    return 0;
}

static unsigned bigEndian32(const unsigned char *at) { return (unsigned)at[0] << 24 | (unsigned)at[1] << 16 | (unsigned)at[2] << 8 | at[3]; }

static int isWholeSgi(const unsigned char *file, size_t size) {
    if (size < 512 || file[0] != 1 || file[1] != 0xda || file[2] > 1 || file[3] != 1 || file[4] || file[5] != 3) return 0;
    size_t w = (size_t)file[6] << 8 | file[7], h = (size_t)file[8] << 8 | file[9], channels = (size_t)file[10] << 8 | file[11], rows = h * channels;
    if (!w || !h || channels < 3 || channels > 4) return 0;
    if (!file[2]) return 512 + w * rows <= size;
    if (512 + 4 * rows > size) return 0;
    for (size_t i = 0; i < rows; i++) {
        size_t at = bigEndian32(file + 512 + 4 * i), x = 0;
        for (int run = 1; run;) {
            if (at >= size) return 0;
            run = file[at++];
            int copied = run & 0x80, n = run & 0x7f;
            at += copied ? (size_t)n : run != 0;
            x += (size_t)n;
            if (at > size || x > w) return 0;
        }
    }
    return 1;
}

static int isDrawableModPicture(const char *path) {
    int w = 0, h = 0;
    readImageSize(path, &w, &h);
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    long size = !fseek(f, 0, SEEK_END) ? ftell(f) : -1;
    unsigned char *file = size > 0 && !fseek(f, 0, SEEK_SET) ? malloc((size_t)size) : NULL;
    int read = file && fread(file, 1, (size_t)size, f) == (size_t)size, png = read && size >= 24 && !memcmp(file, PNG_SIGNATURE, sizeof PNG_SIGNATURE);
    int whole = png ? w > 0 && isWholePng(file, (size_t)size) : read && ((w > 0 && w <= MOD_PICTURE_SIDE_MAX && h <= MOD_PICTURE_SIDE_MAX && isWholeTga(file, (size_t)size)) || isWholeSgi(file, (size_t)size));
    free(file);
    fclose(f);
    return whole || (png && w > 0 && isWholePicture(path));
}

static char *lastPathMark(const char *path) {
    char *slash = strrchr(path, '/'), *back = strrchr(path, '\\');
    return !slash || (back && back > slash) ? back : slash;
}

static int isPartInAnotherCase(const char *path) {
    const char *mark = lastPathMark(path), *name = mark ? mark + 1 : path;
    char stored[MAX_PATH];
    if (!name[0] || !strcmp(name, ".") || !strcmp(name, "..") || strpbrk(name, "*?")) return 0;
    return storageStoredName(path, stored, sizeof stored) && strcmp(stored, name) && !_stricmp(stored, name);
}

static const char *modPictureProblem(const char *path) {
    if (!modPictures.fileExists(path)) return "icon_not_found";
    long long stamp = lookFileStamp(path);
    if (!stamp) return NULL;
    unsigned long long key = modPictureKey(path, stamp);
    if (isGoodModPicture(key)) return NULL;
    char folder[MOD_PICTURE_PATH_SIZE];
    snprintf(folder, sizeof folder, "%s", path);
    char *slash = lastPathMark(folder);
    if (slash) *slash = 0;
    if (isPartInAnotherCase(path) || (slash && isPartInAnotherCase(folder))) return "icon_wrong_case";
    if (!isDrawableModPicture(path)) return "bad_picture";
    noteGoodModPicture(key);
    return NULL;
}

// ---- Stand-ins -----------------------------------------------------------------------------------------
static int replaceModPicture(int kind, int sprite, const char *path) {
    if (modPictureReplaceForTests) return modPictureReplaceForTests(kind, sprite, path);
#ifndef __APPLE__
    return GAME_FN(int (*)(int, int, int, const char *), RVA_REPLACE_SPRITE)(kind, sprite, 0, path);
#else
    return GAME_FN(int (*)(int, int, const char *), RVA_REPLACE_SPRITE)(kind, sprite, path);
#endif
}

static int writeMonsterStandIn(const char *path, int from, int w, int h) {
    unsigned char *out = calloc((size_t)w * (size_t)h, 4), *picture = NULL;
    size_t size = 0;
    unsigned char *trs = readGamePictures("monster.trs", &size);
    int pw = 0, ph = 0;
    if (out && trs && decodeTrsSprite(trs, size, from, &pw, &ph, &picture)) {
        int tall = w * ph > h * pw, dw = tall ? pw * h / ph : w, dh = tall ? h : ph * w / pw;
        for (int y = 0; y < dh; y++)
            for (int x = 0; x < dw; x++)
                memcpy(out + 4 * ((size_t)(h - dh + y) * (size_t)w + (size_t)((w - dw) / 2 + x)), picture + 4 * ((size_t)(y * ph / dh) * (size_t)pw + (size_t)(x * pw / dw)), 4);
        free(picture);
    }
    int ok = out && writeScatterTgaRows(path, w, h, out, 0);
    free(trs);
    free(out);
    return ok;
}

static void giveMonsterStandIn(int monster, int w, int h) {
    int sprite = G32(RVA_MONSTER_SPRITE_NEXT), had;
    unsigned char *record = monsterRecord(monster) + (RVA_MONSTER_SPRITES - RVA_MONSTER_TABLE);
    memcpy(&had, record, sizeof had);
    int from = had >= 0 && had < MONSTER_TRS_SPRITES ? had : 0;
    w = w > STAND_IN_SIDE_MAX ? STAND_IN_SIDE_MAX : w, h = h > STAND_IN_SIDE_MAX ? STAND_IN_SIDE_MAX : h;
    char path[MAX_PATH];
    int ok = buildPath(path, sizeof path, __func__, "%s" USER_DIR_SEP COE5SE_USER_DIR, userDir());
    if (ok) CreateDirectoryA(path, NULL);
    ok = ok && buildPath(path, sizeof path, __func__, "%s" USER_DIR_SEP COE5SE_USER_DIR USER_DIR_SEP "stand_in_%d_%dx%d.tga", userDir(), from, w, h) &&
         (isWholePictureFile(path) || writeMonsterStandIn(path, from, w, h));
    if (ok && replaceModPicture(SPRITE_KIND_MONSTER, sprite, path) >= 0 && replaceModPicture(SPRITE_KIND_MONSTER, sprite + 1, path) >= 0) memcpy(record, &sprite, sizeof sprite);
    else writeLogWarning("monster_stand_in_refused", "reason=%s monster=%d w=%d h=%d", ok ? "picture_not_loaded" : "write_failed", monster, w, h);
}

// ---- The lines -----------------------------------------------------------------------------------------
static void giveTerrainClearPicture(int terrain) {
    if (hasKindPicture(SPRITE_KIND_TERRAIN, terrain, TERRAIN_TRS_SPRITES)) return;
    static const unsigned char clear[NO_PICTURE_SIDE * NO_PICTURE_SIDE * 4];
    char path[MAX_PATH];
    int ok = buildPath(path, sizeof path, __func__, "%s" USER_DIR_SEP COE5SE_USER_DIR, userDir());
    if (ok) CreateDirectoryA(path, NULL);
    ok = ok && buildPath(path, sizeof path, __func__, "%s" USER_DIR_SEP COE5SE_USER_DIR USER_DIR_SEP NO_PICTURE_FILE, userDir()) &&
         writeScatterTgaRows(path, NO_PICTURE_SIDE, NO_PICTURE_SIDE, clear, 1);
    int image = ok ? replaceModPicture(SPRITE_KIND_TERRAIN, terrain, path) : -1;
    if (image < 0) writeLogWarning("terrain_clear_picture_refused", "reason=%s terrain=%d", ok ? "picture_not_loaded" : "write_failed", terrain);
}

static void modPicturesBeforePass(int level) {
    if (level != 2) return;
    modPictures.firstLost = -1;
    cardPicturesBeforePass();
}

static int readModPictureName(const char *args, int mod, const char **name, char *path, size_t size) {
    const char *open = strchr(args, '"'), *close = open ? strchr(open + 1, '"') : NULL;
    int length = close ? (int)(close - open - 1) : 0;
    *name = close ? open + 1 : "";
    int whole = snprintf(path, size, "%s/%.*s", modFolder(mod), length, *name);
    return whole < 0 || whole >= (int)size ? -1 : length;
}

static int readModPictureSize(const char *path, int *w, int *h) { return modPictures.sizeRead(path, w, h) > 0 && *w > 0 && *h > 0; }

static int hasLostPicture(int mod, const char *line) {
    line += strspn(line, " \t");
    if (!modPictures.sizeRead || !spellWordIs(line, strcspn(line, " \t\r\n\""), "spr1")) return 0;
    const char *name;
    char path[MOD_PICTURE_PATH_SIZE];
    int w = 0, h = 0, length = readModPictureName(line + 4, mod, &name, path, sizeof path);
    return length >= 0 && (!length || !readModPictureSize(path, &w, &h));
}

static const char *modPictureLineHook(const char *line, size_t len, int mod, int level) {
    int first = spellWordIs(line, len, "spr1"), second = spellWordIs(line, len, "spr2");
    if ((!first && !second && !spellWordIs(line, len, "spr")) || (level != 2 && level != 4) || !modPictures.fileExists) return line;
    int monster = G32(RVA_MONSTER_CURRENT), terrain = G32(RVA_TERRAIN_CURRENT);
    if (level == 2 && (first || second ? monster : terrain >= 0 ? terrain : G32(RVA_ITEM_CURRENT)) < 0) return line;
    const char *name;
    char path[MOD_PICTURE_PATH_SIZE];
    int nameLength = readModPictureName(line + len, mod, &name, path, sizeof path);
    if (nameLength < 0) return line;
    if (level == 4) return modPictures.fileExists(path) && (unsigned)lookFileStamp(path) ? line : NULL;
    const char *reason = nameLength ? modPictureProblem(path) : "bad_icon";
    int held = second && modPictures.firstLost == monster;
    if (first) modPictures.firstLost = -1;
    if (!reason) return held ? NULL : line;
    char word[8], what[PLANE_ICON_SPEC_MAX + 1];
    snprintf(word, sizeof word, "%.*s", (int)len, line);
    snprintf(what, sizeof what, "%.*s", nameLength, name);
    refuseScatterLine(word, mod, reason, what, line + len, level);
    int w = 0, h = 0;
    if (first) {
        G32(RVA_MONSTER_SPRITE_NEXT) += 2;
        if (nameLength && readModPictureSize(path, &w, &h) && monsterRecord(monster)) giveMonsterStandIn(monster, w, h);
        else modPictures.firstLost = monster;
    } else if (!second && terrain >= 0) giveTerrainClearPicture(terrain);
    else if (!second) G32(RVA_ITEM_SPRITE_NEXT) += 1;
    return NULL;
}

static void modPicturesInit(void) {
    modPictures.fileExists = GAME_FN(int (*)(const char *), RVA_FILE_EXISTS);
    modPictures.sizeRead = GAME_FN(int (*)(const char *, int *, int *), RVA_IMAGE_SIZE_READ);
}
