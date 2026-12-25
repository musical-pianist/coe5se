// ---- Mixed recruits: recxunits, recxcom, recname, recvariant and recnobase -------------------------
#pragma once

enum { MX_UNITS, MX_COM, MX_NAME, MX_VARIANT, MX_NO_BASE, MX_WORDS };

static const char *const mixedRecruitWords[MX_WORDS] = {"recxunits", "recxcom", "recname", "recvariant", "recnobase"};

#define MIXED_FLAG_TERRAIN_LIST  0x200000u
#define MIXED_FLAG_MARK_SHIFT    22
#define MIXED_MARKS              1023
#define MIXED_FLAG_BITS          (MIXED_FLAG_TERRAIN_LIST | ((unsigned)MIXED_MARKS << MIXED_FLAG_MARK_SHIFT))
_Static_assert(CLASS_RECRUITS_MAX <= MIXED_MARKS && SPECIAL_LOCATION_RECRUITS_MAX <= MIXED_MARKS, "a list's offers each fit a mark of their own");

#define MIXED_ROLL_COUNT_STEP    1000000
#define MIXED_SEND_UNITS_MAX     100
#define RECRUIT_ROW_COUNT_X      40.0f
#define RECRUIT_ROW_NAME_X       60.0
#define RECRUIT_ROW_PICTURE_X    5.0f
#define RECRUIT_ROW_PICTURE_SIZE 40
#define RECRUIT_ROW_PRICE_STEP   42.0f
#define RECRUIT_ROW_NAME_GAP     6.0
#define MIXED_PICTURES_MAX       3
#define MIXED_PICTURES_LEFT      1.0f
#define MIXED_PICTURES_RIGHT     3.0f
#define MIXED_PICTURE_SPACE      2.0f
#define MIXED_PICTURE_OVERLAP    (1.0f / 3)

typedef struct {
    char monster[MONSTER_NAME_SIZE];
    int count, commander;
    int variant;
    int number;
} MixedUnits;

typedef struct {
    int cls, offer;
    int mark;
    unsigned common, whole;
    char name[MONSTER_NAME_SIZE];
    MixedUnits *units;
    int count, capacity;
    char (*variants)[MONSTER_NAME_SIZE];
    int variantCount, variantCapacity;
    signed char *variantNoBase;
    int variantNoBaseCapacity;
    int noBase;
    int noBaseMod, noBaseLine;
    int open;
    int mod, line;
    int nameless;
    int emptyTold;
} MixedOffer;

static struct {
    MixedOffer *list;
    int count, capacity;
    int hooks;
} mixedRecruits;

static short mixedFigures[SPRITES_PER_KIND];

static unsigned char *mixedRecordAt(int cls, int offer) {
    unsigned char *list = cls == REC_BONUS_TERRAIN_LIST ? gameBase + RVA_SPECIAL_LOCATION_RECRUITS
                                                        : tableAddress(TABLE_CLASS_RECRUITS) + (size_t)cls * CLASS_RECRUITS_SIZE;
    return list + (size_t)offer * CLASS_RECRUIT_SIZE;
}

static MixedOffer *findMixedOffer(int cls, int offer) {
    for (int i = 0; i < mixedRecruits.count; i++)
        if (mixedRecruits.list[i].cls == cls && mixedRecruits.list[i].offer == offer) return &mixedRecruits.list[i];
    return NULL;
}

static int gameOfferFlags(int flags) { return (int)((unsigned)flags & ~MIXED_FLAG_BITS); }

static int mixedMarkOf(int flags) { return (int)((unsigned)flags >> MIXED_FLAG_MARK_SHIFT) & MIXED_MARKS; }

static const char *mixedPlainName(const char *name) {
    return name[0] && name[1] == ':' ? name + 2 : name[0] && name[1] && name[2] == ':' ? name + 3 : name;
}

static void dropMixedOffer(MixedOffer *o) {
    free(o->units);
    free(o->variants);
    free(o->variantNoBase);
    *o = mixedRecruits.list[--mixedRecruits.count];
}

static void dropClassMixedOffers(int cls) {
    for (int i = mixedRecruits.count - 1; i >= 0; i--)
        if (mixedRecruits.list[i].cls == cls) dropMixedOffer(&mixedRecruits.list[i]);
}

static void moveTerrainListMixedOffer(int from, int to) {
    MixedOffer *o = findMixedOffer(REC_BONUS_TERRAIN_LIST, from);
    if (!o) return;
    if (to < 0) {
        dropMixedOffer(o);
        return;
    }
    o->offer = to;
}

static void mixedRecruitsBeforePass(int level) {
    if (level != 2) return;
    while (mixedRecruits.count) dropMixedOffer(&mixedRecruits.list[mixedRecruits.count - 1]);
    memset(mixedFigures, 0, sizeof mixedFigures);
}

// ---- The marks -------------------------------------------------------------------------------------
static int mixedLeadCount(const MixedOffer *o) { return *(const int *)(mixedRecordAt(o->cls, o->offer) + RECRUIT_COUNT); }
static const char *mixedLeadName(const MixedOffer *o) { return mixedPlainName((const char *)mixedRecordAt(o->cls, o->offer) + RECRUIT_MONSTER_NAME); }

static int nextMixedUnits(const MixedOffer *o, int i, int group) {
    while (++i < o->count)
        if (o->units[i].variant == group) return i;
    return -1;
}

static int countMixedGroup(const MixedOffer *o, int group) {
    int lines = 0;
    for (int i = -1; (i = nextMixedUnits(o, i, group)) >= 0;) lines++;
    return lines;
}

static int mixedNoBaseWord(const MixedOffer *o, int variant) {
    return variant < 0 || o->variantNoBase[variant] < 0 ? o->noBase : o->variantNoBase[variant];
}

static int mixedLeavesBaseOut(const MixedOffer *o, int variant) {
    return mixedNoBaseWord(o, variant) && (nextMixedUnits(o, -1, 0) >= 0 || (variant >= 0 && nextMixedUnits(o, -1, variant + 1) >= 0));
}

static int compareMixedGroup(const MixedOffer *a, const MixedOffer *b, int group) {
    for (int i = -1, k = -1;;) {
        i = nextMixedUnits(a, i, group), k = nextMixedUnits(b, k, group);
        if (i < 0 || k < 0) return (i >= 0) - (k >= 0);
        const MixedUnits *u = &a->units[i], *v = &b->units[k];
        int d = _stricmp(u->monster, v->monster);
        if (!d) d = u->commander - v->commander;
        if (!d) d = (u->count > v->count) - (u->count < v->count);
        if (d) return d;
    }
}

static int compareMixedGifts(const MixedOffer *a, const MixedOffer *b) {
    int d = _stricmp(mixedLeadName(a), mixedLeadName(b));
    if (!d) d = (mixedLeadCount(a) > mixedLeadCount(b)) - (mixedLeadCount(a) < mixedLeadCount(b));
    if (!d) d = strcmp(a->name, b->name);
    if (!d) d = a->noBase - b->noBase;
    if (!d) d = countMixedGroup(a, 0) - countMixedGroup(b, 0);
    if (!d) d = compareMixedGroup(a, b, 0);
    if (!d) d = a->variantCount - b->variantCount;
    for (int i = 0; !d && i < a->variantCount; i++) d = strcmp(a->variants[i], b->variants[i]);
    for (int i = 0; !d && i < a->variantCount; i++) d = compareMixedGroup(a, b, i + 1);
    for (int i = 0; !d && i < a->variantCount; i++) d = mixedNoBaseWord(a, i) - mixedNoBaseWord(b, i);
    return d;
}
static int compareMixedMarking(const void *a, const void *b) {
    const MixedOffer *x = *(const MixedOffer *const *)a, *y = *(const MixedOffer *const *)b;
    return x->cls != y->cls ? (x->cls > y->cls) - (x->cls < y->cls) : compareMixedGifts(x, y);
}

static unsigned addMixedHash(unsigned hash, const char *text, int number) {
    for (; *text; text++) hash = (hash ^ (unsigned char)(*text >= 'A' && *text <= 'Z' ? *text - 'A' + 'a' : *text)) * 16777619u;
    for (int i = 0; i < 4; i++) hash = (hash ^ ((unsigned)number >> 8 * i & 0xff)) * 16777619u;
    return hash;
}
static unsigned addMixedGroupHash(unsigned hash, const MixedOffer *o, int group) {
    for (int i = -1; (i = nextMixedUnits(o, i, group)) >= 0;) hash = addMixedHash(hash, o->units[i].monster, o->units[i].count * 2 + o->units[i].commander);
    return hash;
}
static unsigned addMixedVariantHash(unsigned hash, const MixedOffer *o, int variant) {
    hash = addMixedGroupHash(hash, o, variant + 1);
    return mixedNoBaseWord(o, variant) == o->noBase ? hash : addMixedHash(hash, mixedRecruitWords[MX_NO_BASE], mixedNoBaseWord(o, variant));
}
static unsigned hashMixedMark(const MixedOffer *o) {
    unsigned hash = addMixedGroupHash(addMixedHash(addMixedHash(2166136261u, mixedLeadName(o), mixedLeadCount(o)), o->name, countMixedGroup(o, 0)), o, 0);
    return o->noBase ? addMixedHash(hash, mixedRecruitWords[MX_NO_BASE], 1) : hash;
}
static unsigned hashMixedGifts(const MixedOffer *o, int whole) {
    unsigned hash = addMixedHash(hashMixedMark(o), "", o->cls == REC_BONUS_TERRAIN_LIST);
    for (int i = 0; whole && i < o->variantCount; i++) hash = addMixedVariantHash(addMixedHash(hash, o->variants[i], countMixedGroup(o, i + 1)), o, i);
    return hash;
}
static int mixedMarkOfHash(unsigned hash) { return (int)((hash ^ hash >> 16) % MIXED_MARKS) + 1; }

static int mixedOfferHasTwin(const MixedOffer *o) {
    for (int i = 0; i < mixedRecruits.count; i++)
        if (mixedRecruits.list[i].cls == o->cls && mixedRecruits.list[i].common == o->common && mixedRecruits.list[i].whole != o->whole) return 1;
    return 0;
}

static int mixedOfferIsNameless(const MixedOffer *o) { return o->count && !o->name[0]; }

static int isConsolePasteOpen(void);
static int sayConsoleMixedNameless(const char *word, const char *monster);
static int sayConsoleMixedEmpty(const char *word, const char *monster);
static void refuseNamelessMixedOffers(void) {
    if (isConsolePasteOpen()) return;
    for (int i = 0; i < mixedRecruits.count; i++) {
        MixedOffer *o = &mixedRecruits.list[i];
        int told = o->nameless;
        o->nameless = mixedOfferIsNameless(o);
        if (!o->nameless || told || sayConsoleMixedNameless(mixedRecruitWords[o->units[o->count - 1].commander ? MX_COM : MX_UNITS], mixedLeadName(o))) continue;
        refuseC5mLine(mixedRecruitWords[o->units[0].commander ? MX_COM : MX_UNITS], spellModName(o->mod), "no_name", "line=%d monster=%.48s", o->line, mixedLeadName(o));
    }
}

static int emptyMixedVariant(const MixedOffer *o) {
    for (int v = o->variantCount ? 0 : -1; v < o->variantCount; v++)
        if (mixedNoBaseWord(o, v) && !mixedLeavesBaseOut(o, v)) return v;
    return -2;
}

static void refuseEmptyMixedOffers(void) {
    if (isConsolePasteOpen()) return;
    for (int i = 0; i < mixedRecruits.count; i++) {
        MixedOffer *o = &mixedRecruits.list[i];
        int variant = emptyMixedVariant(o), told = o->emptyTold;
        o->emptyTold = variant >= -1;
        if (!o->emptyTold || told || o->nameless || sayConsoleMixedEmpty(mixedRecruitWords[MX_NO_BASE], mixedLeadName(o))) continue;
        refuseC5mLine(mixedRecruitWords[MX_NO_BASE], spellModName(o->noBaseMod), "no_units", "line=%d monster=%.48s variant=%.47s", o->noBaseLine, mixedLeadName(o),
                      variant >= 0 ? o->variants[variant] : "");
    }
}

static void mixedRecruitsAfterPass(int level) {
    if (level != 2 || !mixedRecruits.count) return;
    refuseNamelessMixedOffers();
    refuseEmptyMixedOffers();
    static MixedOffer **sorted;
    static int capacity;
    if (!growList((void **)&sorted, &capacity, mixedRecruits.count, sizeof *sorted)) {
        writeLogWarning("mixed_recruits_unmarked", "reason=out_of_memory offers=%d", mixedRecruits.count);
        return;
    }
    for (int i = 0; i < mixedRecruits.count; i++) {
        MixedOffer *o = sorted[i] = &mixedRecruits.list[i];
        o->common = hashMixedGifts(o, 0), o->whole = hashMixedGifts(o, 1);
        for (int k = 0; k < o->count; k++) o->units[k].number = monsterByName(o->units[k].monster);
    }
    qsort(sorted, (size_t)mixedRecruits.count, sizeof *sorted, compareMixedMarking);
    for (int i = 0, first = 0; i < mixedRecruits.count; i++) {
        MixedOffer *o = sorted[i];
        if (o->cls != sorted[first]->cls || _stricmp(mixedLeadName(o), mixedLeadName(sorted[first]))) first = i;
        o->mark = mixedOfferIsNameless(o) || (!o->name[0] && !o->variantCount) ? 0 : i > first && !compareMixedGifts(sorted[i - 1], o) ? sorted[i - 1]->mark : mixedMarkOfHash(mixedOfferHasTwin(o) ? o->whole : hashMixedMark(o));
        for (int k = first; o->mark && k < i; k++) {
            if (sorted[k]->mark != o->mark || !compareMixedGifts(sorted[k], o)) continue;
            o->mark = o->mark % MIXED_MARKS + 1;
            k = first - 1;
        }
        int *flags = (int *)(mixedRecordAt(o->cls, o->offer) + RECRUIT_FLAGS);
        unsigned bits = o->mark ? (o->cls == REC_BONUS_TERRAIN_LIST ? MIXED_FLAG_TERRAIN_LIST : 0) | (unsigned)o->mark << MIXED_FLAG_MARK_SHIFT : 0;
        *flags = (int)((unsigned)gameOfferFlags(*flags) | bits);
    }
}

// ---- Reading the lines ---------------------------------------------------------------------------
static int installMixedRecruitHooks(void);
static int recruitVariantNamed(const MixedOffer *o, const char *name);

static int mixedRecruitWordOf(const char *line, size_t len) {
    int word = 0;
    while (word < MX_WORDS && (strlen(mixedRecruitWords[word]) != len || strncmp(mixedRecruitWords[word], line, len))) word++;
    return word;
}

static const char *readMixedText(const char *args, char *out, size_t size) {
    skipSpaces(&args);
    const char *close = *args == '"' ? strchr(args + 1, '"') : NULL;
    if (!close) return NULL;
    snprintf(out, size, "%.*s", (int)(close - args - 1), args + 1);
    return close + 1;
}

static MixedOffer *mixedOfferFor(int cls, int offer) {
    MixedOffer *o = findMixedOffer(cls, offer);
    if (o) return o;
    if (!growList((void **)&mixedRecruits.list, &mixedRecruits.capacity, mixedRecruits.count + 1, sizeof *mixedRecruits.list)) return NULL;
    o = &mixedRecruits.list[mixedRecruits.count++];
    *o = (MixedOffer){.cls = cls, .offer = offer};
    return o;
}

static void readMixedNoBaseWord(const char *args, int cls, int offer, int mod) {
    const char *call = mixedRecruitWords[MX_NO_BASE];
    int on = readOnOff(args);
    if (on < 0) {
        refuseC5mLine(call, spellModName(mod), "bad_value", "line=%d text=%.60s", G32(RVA_MOD_LINE), args);
        return;
    }
    if (!installMixedRecruitHooks()) {
        refuseC5mLine(call, spellModName(mod), "site_unavailable", "line=%d", G32(RVA_MOD_LINE));
        return;
    }
    MixedOffer *o = mixedOfferFor(cls, offer);
    if (!o) {
        refuseC5mLine(call, spellModName(mod), "out_of_memory", "line=%d", G32(RVA_MOD_LINE));
        return;
    }
    if (o->open) o->variantNoBase[o->open - 1] = (signed char)on;
    else o->noBase = on;
    if (on) o->noBaseMod = mod, o->noBaseLine = G32(RVA_MOD_LINE);
}

static void readMixedRecruitWord(int word, const char *args, int cls, int offer, int mod) {
    if (word == MX_NO_BASE) {
        readMixedNoBaseWord(args, cls, offer, mod);
        return;
    }
    const char *call = mixedRecruitWords[word];
    char text[MONSTER_NAME_SIZE + 1] = "";
    const char *p = readMixedText(args, text, sizeof text);
    int count = 1;
    int named = word == MX_NAME || word == MX_VARIANT;
    if (!p || (word == MX_UNITS && (!readInt(&p, &count) || count < 1)) || (word == MX_VARIANT && !text[0]) || (named && textDrawsNothing(text)) || !isLineEnd(p)) {
        refuseC5mLine(call, spellModName(mod), "bad_value", "line=%d text=%.60s", G32(RVA_MOD_LINE), args);
        return;
    }
    char drawn[sizeof text];
    if (named) snprintf(text, sizeof text, "%s", leaveOutUnseenLetters(text, drawn, sizeof drawn));
    if (!named && (strlen(text) >= MONSTER_NAME_SIZE || monsterByName(text) < 0)) {
        refuseC5mLine(call, spellModName(mod), "unknown_monster", "line=%d monster=%.48s", G32(RVA_MOD_LINE), text);
        return;
    }
    if (!installMixedRecruitHooks()) {
        refuseC5mLine(call, spellModName(mod), "site_unavailable", "line=%d", G32(RVA_MOD_LINE));
        return;
    }
    MixedOffer *o = mixedOfferFor(cls, offer);
    int variant = word == MX_VARIANT ? recruitVariantNamed(o, text) : 0;
    if (!o || (!named && !growList((void **)&o->units, &o->capacity, o->count + 1, sizeof *o->units)) ||
        (variant < 0 && !growList((void **)&o->variants, &o->variantCapacity, o->variantCount + 1, sizeof *o->variants)) ||
        (variant < 0 && !growList((void **)&o->variantNoBase, &o->variantNoBaseCapacity, o->variantCount + 1, sizeof *o->variantNoBase))) {
        refuseC5mLine(call, spellModName(mod), "out_of_memory", "line=%d", G32(RVA_MOD_LINE));
        return;
    }
    if (word == MX_NAME) {
        snprintf(o->name, sizeof o->name, "%s", text);
    } else if (word == MX_VARIANT) {
        if (variant < 0) {
            variant = o->variantCount++;
            snprintf(o->variants[variant], sizeof *o->variants, "%s", text);
            o->variantNoBase[variant] = -1;
        }
        o->open = variant + 1;
    } else {
        if (!o->count) o->mod = mod, o->line = G32(RVA_MOD_LINE);
        o->nameless = 0;
        MixedUnits *u = &o->units[o->count++];
        *u = (MixedUnits){.count = count, .commander = word == MX_COM, .variant = o->open, .number = -1};
        snprintf(u->monster, sizeof u->monster, "%.*s", (int)sizeof u->monster - 1, text);
    }
}

static int mixedRecruitLineHook(const char *line, size_t len, int mod, int level) {
    if (level != 2) return 0;
    int cls = G32(RVA_CLASS_CURRENT), offer = G32(RVA_CLASS_LAST_RECRUIT);
    if (len == sizeof "clearrec" - 1 && !strncmp(line, "clearrec", len)) {
        dropClassMixedOffers(cls);
        return 0;
    }
    int word = mixedRecruitWordOf(line, len);
    if (word == MX_WORDS) return 0;
    if (cls < 0 || cls >= tableRecords(TABLE_CLASS_RECRUITS)) return 0;
    if (!featureOn(FEATURE_MOD_SETTINGS)) {
        refuseC5mLine(mixedRecruitWords[word], spellModName(mod), "site_unavailable", "line=%d", G32(RVA_MOD_LINE));
        return 1;
    }
    if (offer < 0 || offer >= CLASS_RECRUITS_MAX) return 1;
    readMixedRecruitWord(word, line + len, cls, offer, mod);
    return 1;
}

// ---- A shop entry's lines -------------------------------------------------------------------------
static const MixedOffer *mixedOfferOfEntry(int player, int entry, int buying) {
    if (player < 0 || player >= PLAYER_SLOTS || entry < 0 || entry >= SHOP_OFFERS_MAX) return NULL;
    int flags = PSLOT32(RVA_SHOP_OFFER_FLAGS + (size_t)entry * 4, player, PLAYER_BLOCK_SIZE), mark = mixedMarkOf(flags);
    if (!mark) return NULL;
    int cls = (unsigned)flags & MIXED_FLAG_TERRAIN_LIST ? REC_BONUS_TERRAIN_LIST : PSLOT16(RVA_SLOT_CLASS, player, 2);
    int monster = PSLOT32(RVA_SHOP_OFFERS + (size_t)entry * 4, player, PLAYER_BLOCK_SIZE);
    int count = PSLOT32(RVA_SHOP_OFFER_COUNTS + (size_t)entry * 4, player, PLAYER_BLOCK_SIZE) % MIXED_ROLL_COUNT_STEP;
    const unsigned char *sold = monster >= 0 && monster < tableRecords(TABLE_MONSTER) ? monsterRecord(monster) : NULL;
    for (int i = 0; sold && i < mixedRecruits.count * 2; i++) {
        const MixedOffer *o = &mixedRecruits.list[i % mixedRecruits.count];
        int theirs = i < mixedRecruits.count || !o->mark ? o->mark : mixedMarkOfHash(o->whole);
        if (o->cls != cls || theirs != mark || !recordNameIs(sold, MONSTER_NAME_SIZE, mixedLeadName(o))) continue;
        int own = mixedLeadCount(o) < 1 ? 1 : mixedLeadCount(o);
        if (count < 1 || count == own) return o;
    }
    if (buying) writeLogWarning("mixed_offer_unknown", "reason=offer_changed player=%d entry=%d class=%d mark=%d monster=%d count=%d", player, entry, cls, mark, monster, count);
    return NULL;
}

static const char *mixedCountName(int count, const char *monster, int translated, char out[TRANSLATED_SIZE]) {
    char name[112] = "";
    GAME_FN(const char *(*)(int, const char *, char *), RVA_COUNT_NAME_TEXT)(count, mixedPlainName(monster), name);
    if (translated) return translateText(name, out, TRANSLATED_SIZE);
    snprintf(out, TRANSLATED_SIZE, "%s", name);
    return out;
}
static const char *(*mixedCountNameOf)(int count, const char *monster, int translated, char *out) = mixedCountName;

static int mixedUnitsIn(const MixedUnits *u, int variant) { return !u->variant || u->variant == variant + 1; }

// ---- The shop's roll -----------------------------------------------------------------------------
static int sameMixedOffer(const MixedOffer *a, const MixedOffer *b) {
    const unsigned char *ra = mixedRecordAt(a->cls, a->offer), *rb = mixedRecordAt(b->cls, b->offer);
    if (_strnicmp((const char *)ra + RECRUIT_MONSTER_NAME, (const char *)rb + RECRUIT_MONSTER_NAME, MONSTER_NAME_SIZE) ||
        *(const int *)(ra + RECRUIT_TERRAIN) != *(const int *)(rb + RECRUIT_TERRAIN))
        return 0;
    return !compareMixedGifts(a, b);
}

static int mixedRecruitRollCount(const unsigned char *record) {
    if (!mixedRecruits.count) return 0;
    if (!mixedMarkOf(*(const int *)(record + RECRUIT_FLAGS))) return 0;
    int cls, offer, count = *(const int *)(record + RECRUIT_COUNT);
    if (count < 1 || count >= MIXED_ROLL_COUNT_STEP || !recBonusOfferOf(record, &cls, &offer)) return 0;
    const MixedOffer *o = findMixedOffer(cls, offer);
    if (!o) return 0;
    int place = offer;
    for (int i = 0; i < mixedRecruits.count; i++) {
        const MixedOffer *other = &mixedRecruits.list[i];
        if (other->cls == cls && other->offer < place && sameMixedOffer(other, o)) place = other->offer;
    }
    return count + MIXED_ROLL_COUNT_STEP * (place + 1);
}

static void mixedRecruitAfterRoll(int player, const unsigned char *record, int entryBefore) {
    if (!mixedRecruits.count) return;
    int entry = PSLOT32(RVA_SHOP_LAST, player, PLAYER_BLOCK_SIZE);
    if (!mixedMarkOf(*(const int *)(record + RECRUIT_FLAGS))) return;
    if (entry <= entryBefore || entry >= SHOP_OFFERS_MAX) return;
    const MixedOffer *o = mixedOfferOfEntry(player, entry, 0);
    if (!o) return;
    static char own[TRANSLATED_SIZE], line[TRANSLATED_SIZE + 40];
    char written[160];
    const char *title = shopOfferLine(player, entry, written, sizeof written);
    int count = PSLOT32(RVA_SHOP_OFFER_COUNTS + (size_t)entry * 4, player, PLAYER_BLOCK_SIZE) % MIXED_ROLL_COUNT_STEP;
    int gold = PSLOT32(RVA_SHOP_COSTS + (size_t)entry * SHOP_COST_COUNT * 4, player, PLAYER_BLOCK_SIZE);
    mixedCountNameOf(count, (const char *)monsterRecord(PSLOT32(RVA_SHOP_OFFERS + (size_t)entry * 4, player, PLAYER_BLOCK_SIZE)), 0, own);
    snprintf(line, sizeof line, "%d %s for %d gold.", o->name[0] ? 1 : count, o->name[0] ? o->name : own, gold);
    replaceShopOfferLine(player, title, written, line);
}

static void restoreMixedRecruitCounts(int player) {
    if (!mixedRecruits.count || player < 0 || player >= PLAYER_SLOTS) return;
    int last = PSLOT32(RVA_SHOP_LAST, player, PLAYER_BLOCK_SIZE);
    for (int e = 0; e <= last && e < SHOP_OFFERS_MAX; e++) {
        int *count = &PSLOT32(RVA_SHOP_OFFER_COUNTS + (size_t)e * 4, player, PLAYER_BLOCK_SIZE);
        if (*count >= MIXED_ROLL_COUNT_STEP && mixedMarkOf(PSLOT32(RVA_SHOP_OFFER_FLAGS + (size_t)e * 4, player, PLAYER_BLOCK_SIZE)))
            *count %= MIXED_ROLL_COUNT_STEP;
    }
}

// ---- The buy --------------------------------------------------------------------------------------
static int gameMixedMonster(const char *name) {
    int monster = GAME_FN(int (*)(const char *, int), RVA_FIND_MONSTER)(name, 1);
    return monster < 0 ? -1 : GAME_FN(int (*)(int), RVA_MONSTER_VARIANT)(monster);
}
static int gameMixedUnit(int x, int y, int player, int commander, int monster) {
    return ((int (*)(int, int, int, int, int))siteEntry(SITE_NEW_UNIT, GAME_PTR(RVA_NEW_UNIT)))(x, y, player, commander, monster);
}
static int gameMixedCommander(int x, int y, int player, int monster) {
    return GAME_FN(int (*)(int, int, int, int), RVA_NEW_COMMANDER)(x, y, player, monster);
}
static void gameMixedDone(int player, int x, int y) {
    rebuildSquareArmyHook(x, y);
    updateSightHook(player, x - SPAWN_SIGHT_RADIUS, y - SPAWN_SIGHT_RADIUS, x + SPAWN_SIGHT_RADIUS, y + SPAWN_SIGHT_RADIUS);
    GAME_FN(void (*)(void), RVA_RESET_SQUARE_CACHE)();
}
static void gameMixedRemove(int unit) { ((u64 (*)(u64))siteEntry(SITE_REMOVE_UNIT, GAME_PTR(RVA_REMOVE_UNIT)))((u64)(unsigned)unit); }
static void gameMixedSend(int player, int count, const int *units) {
    if (isNetworkClient()) GAME_FN(void (*)(int, int, const int *), RVA_NET_SEND_UNITS)(player, count, units);
}
static int gameMixedUpgrade(int player, int x, int y, const char *limiter, int monster, int commander, int lead, int ai) {
    int unit = GAME_FN(int (*)(int, int, int, const char *), RVA_FIND_UPGRADE_UNIT)(player, x, y, limiter);
    if (unit < 0 || unit >= UNIT_TABLE_MAX) return -1;
    int is = commanderOfUnit(unit);
    if (!lead || is >= 0) {
        upgradeUnitInPlace(unit, monster, ai && !lead);
        if (!lead && is < 0 && commander >= 0) G32(RVA_UNIT_LEADER + (size_t)unit * UNIT_SIZE) = commander;
        return lead ? is : unit;
    }
    int made = GAME_FN(int (*)(int, int, int, int), RVA_NEW_COMMANDER)(x, y, player, monster);
    if (made < 0 || made >= COMMANDER_TABLE_MAX) return -1;
    upgradeUnitInPlace(unit, monster, 1);
    giveCommanderUnit(made, unit);
    return made;
}
static struct {
    int (*monster)(const char *name);
    int (*unit)(int x, int y, int player, int commander, int monster);
    int (*commander)(int x, int y, int player, int monster);
    void (*done)(int player, int x, int y);
    void (*send)(int player, int count, const int *units);
    void (*remove)(int unit);
    int (*upgrade)(int player, int x, int y, const char *limiter, int monster, int commander, int lead, int ai);
} mixedCalls = {gameMixedMonster, gameMixedUnit, gameMixedCommander, gameMixedDone, gameMixedSend, gameMixedRemove, gameMixedUpgrade};

typedef struct {
    const MixedOffer *offer;
    int player, entry, variant, ai;
    int noBase;
    int gameLine;
    int upgrades;
    int monster, count;
    char name[SHOP_OFFER_TEXT_SIZE], limiter[SHOP_OFFER_TEXT_SIZE + 1];
} MixedBuy;

static char *mixedEntryName(int player, int entry) { return (char *)playerSlotAddress(RVA_SHOP_OFFER_NAMES + (size_t)entry * SHOP_OFFER_TEXT_SIZE, player, PLAYER_BLOCK_SIZE); }

static int firstMixedLine(const MixedOffer *o, int variant) {
    for (int i = 0; i < o->count; i++)
        if (mixedUnitsIn(&o->units[i], variant)) return i;
    return -1;
}

static MixedBuy startMixedBuy(const MixedOffer *o, int player, int entry, int variant, int ai) {
    MixedBuy b = {.offer = o, .player = player, .entry = entry, .variant = variant, .ai = ai, .gameLine = -1};
    if (!o || !mixedLeavesBaseOut(o, variant)) return b;
    int *monster = &PSLOT32(RVA_SHOP_OFFERS + (size_t)entry * 4, player, PLAYER_BLOCK_SIZE), *count = &PSLOT32(RVA_SHOP_OFFER_COUNTS + (size_t)entry * 4, player, PLAYER_BLOCK_SIZE);
    b.noBase = 1, b.monster = *monster, b.count = *count;
    memcpy(b.name, mixedEntryName(player, entry), sizeof b.name);
    memcpy(b.limiter, playerSlotAddress(RVA_SHOP_OFFER_LIMITS + (size_t)entry * SHOP_OFFER_TEXT_SIZE, player, PLAYER_BLOCK_SIZE), SHOP_OFFER_TEXT_SIZE);
    b.upgrades = b.limiter[0] ? b.count : 0;
    int first = firstMixedLine(o, variant);
    const MixedUnits *u = &o->units[first];
    *mixedEntryName(player, entry) = 0, *count = 0;
    if (!ai || u->commander || u->number < 0 || (b.limiter[0] && u->count > b.count)) return b;
    *monster = u->number, *count = u->count;
    b.gameLine = first;
    if (b.limiter[0]) b.upgrades -= u->count;
    return b;
}

static void endMixedBuy(const MixedBuy *b) {
    if (!b->noBase) return;
    PSLOT32(RVA_SHOP_OFFERS + (size_t)b->entry * 4, b->player, PLAYER_BLOCK_SIZE) = b->monster;
    if (b->ai || !(PSLOT32(RVA_SHOP_OFFER_FLAGS + (size_t)b->entry * 4, b->player, PLAYER_BLOCK_SIZE) & SHOP_FLAG_ONCE)) PSLOT32(RVA_SHOP_OFFER_COUNTS + (size_t)b->entry * 4, b->player, PLAYER_BLOCK_SIZE) = b->count;
    memcpy(mixedEntryName(b->player, b->entry), b->name, sizeof b->name);
}

static int makeMixedUnit(MixedBuy *b, const MixedUnits *u, int monster, int x, int y, int commander, int *full) {
    int made = -1;
    if (b->upgrades > 0) {
        b->upgrades--;
        made = mixedCalls.upgrade(b->player, x, y, b->limiter, monster, commander, u->commander, b->ai);
        if (made >= 0 || !b->ai) return made;
    }
    made = u->commander ? mixedCalls.commander(x, y, b->player, monster) : mixedCalls.unit(x, y, b->player, commander, monster);
    *full = made < 0 || (u->commander && made >= COMMANDER_TABLE_MAX);
    return *full ? -1 : made;
}

static int addMixedUnits(MixedBuy *b, int x, int y, int commander) {
    const MixedOffer *o = b->offer;
    int player = b->player, send[MIXED_SEND_UNITS_MAX], sending = 0, made = 0, commanders = 0, full = 0, leader = commander, first = -1;
    int gave = b->gameLine >= 0 ? o->units[b->gameLine].count : 0;
    for (int i = 0; i < o->count && !full; i++) {
        const MixedUnits *u = &o->units[i];
        if (!mixedUnitsIn(u, b->variant) || i == b->gameLine) continue;
        for (int n = 0; n < u->count && !full; n++) {
            int monster = mixedCalls.monster(u->monster);
            if (monster < 0) {
                writeLogWarning("mixed_recruit_no_monster", "reason=unknown_monster player=%d monster=%s", player, u->monster);
                break;
            }
            int unit = makeMixedUnit(b, u, monster, x, y, commander, &full);
            if (unit < 0) continue;
            if (u->commander) {
                commander = unit, unit = G32(RVA_COMMANDERS + (size_t)unit * COMMANDER_SIZE);
                if (!commanders++) first = commander;
            }
            made++;
            send[sending++] = unit;
            if (sending < MIXED_SEND_UNITS_MAX) continue;
            mixedCalls.send(player, sending, send);
            sending = 0;
        }
    }
    if (sending) mixedCalls.send(player, sending, send);
    if (made) mixedCalls.done(player, x, y);
    if (full) writeLogWarning("mixed_recruit_cut", "reason=no_free_slot player=%d entry=%d", player, b->entry);
    writeLog("mixed_recruit_bought", "player=%d entry=%d x=%d y=%d leader=%d added=%d commanders=%d recnobase=%d name=%s variant=%s", player, b->entry, x, y, leader, made + gave,
             commanders, b->noBase, o->name, b->variant >= 0 ? o->variants[b->variant] : "");
    return first;
}

static int recruitVariantOfAi(const MixedOffer *o);
static int pickedRecruitVariant(int player, int entry, const MixedOffer *o);
static int recruitVariantOfBuy(int player, int entry, int x, int y, const MixedOffer *o);

static MixedBuy mixedAiBuy;

static int startMixedRecruits(int player, int entry, int shown) {
    const MixedOffer *o = mixedOfferOfEntry(player, entry, 1);
    if (o && !o->count) o = NULL;
    mixedAiBuy = startMixedBuy(o, player, entry, !o ? -1 : shown ? pickedRecruitVariant(player, entry, o) : recruitVariantOfAi(o), 1);
    return mixedAiBuy.noBase;
}

static int endMixedRecruits(int x, int y, int commander, int sold) {
    MixedBuy b = mixedAiBuy;
    mixedAiBuy.offer = NULL;
    endMixedBuy(&b);
    int first = b.offer && sold ? addMixedUnits(&b, x, y, commander) : -1;
    return b.noBase ? first : commander;
}

static struct {
    int *units;
    int count, capacity;
} mixedBefore;

static int mixedUnitMonster(int unit) { return unit >= 0 && unit < UNIT_TABLE_MAX ? (short)G16(RVA_UNIT_MONSTER + (size_t)unit * UNIT_SIZE) : -1; }

static void noteCommandersBeforeBuy(void) {
    int count = G32(RVA_LAST_COMMANDER) + 1;
    if (count > COMMANDER_TABLE_MAX) count = COMMANDER_TABLE_MAX;
    mixedBefore.count = 0;
    if (count < 0 || !growList((void **)&mixedBefore.units, &mixedBefore.capacity, count * 2 + 2, sizeof *mixedBefore.units)) {
        mixedBefore.count = -1;
        writeLogWarning("mixed_recruit_leader_unknown", "reason=out_of_memory");
        return;
    }
    for (int c = 0; c < count; c++) {
        int unit = G32(RVA_COMMANDERS + (size_t)c * COMMANDER_SIZE);
        mixedBefore.units[2 * c] = unit, mixedBefore.units[2 * c + 1] = mixedUnitMonster(unit);
    }
    mixedBefore.count = count;
}

static int commanderOfBuy(int player, int x, int y) {
    int last = G32(RVA_LAST_COMMANDER);
    for (int c = 0; mixedBefore.count >= 0 && c <= last && c < COMMANDER_TABLE_MAX; c++) {
        int unit = G32(RVA_COMMANDERS + (size_t)c * COMMANDER_SIZE);
        size_t at = (size_t)unit * UNIT_SIZE;
        if (unit < 0 || unit >= UNIT_TABLE_MAX || (short)G16(RVA_UNIT_PLAYER + at) != player || G32(RVA_UNIT_X + at) != x || G32(RVA_UNIT_X + 4 + at) != y) continue;
        if (c >= mixedBefore.count || mixedBefore.units[2 * c] != unit || mixedBefore.units[2 * c + 1] != mixedUnitMonster(unit)) return c;
    }
    return -1;
}

static int entrySellsCommander(int player, int entry) {
    return *(const char *)playerSlotAddress(RVA_SHOP_OFFER_NAMES + (size_t)entry * SHOP_OFFER_TEXT_SIZE, player, PLAYER_BLOCK_SIZE) != 0;
}

static int (*nextMixedRecruitBuy)(int player, int offer, int x, int y);
static int mixedRecruitBuyHook(int player, int offer, int x, int y) {
    const MixedOffer *o = mixedOfferOfEntry(player, offer, 1);
    if (!o || !o->count) return nextMixedRecruitBuy(player, offer, x, y);
    MixedBuy b = startMixedBuy(o, player, offer, recruitVariantOfBuy(player, offer, x, y, o), 0);
    int commander = entrySellsCommander(player, offer);
    if (commander) noteCommandersBeforeBuy();
    int r = nextMixedRecruitBuy(player, offer, x, y);
    endMixedBuy(&b);
    addMixedUnits(&b, x, y, commander ? commanderOfBuy(player, x, y) : -1);
    return r;
}

static int buyMixedForScript(const AiRecruitCalls *g, int player, int entry, int x, int y, int shown, int *commander) {
    MixedBuy outer = mixedAiBuy;
    int sells = entrySellsCommander(player, entry), noBase = startMixedRecruits(player, entry, shown), made = -1;
    if (sells && !noBase) {
        made = g->buyCommander(player, entry, x, y);
        g->makeSpawnbooster(made);
    } else {
        g->buyTroops(player, entry, x, y);
    }
    int brought = !sells || noBase || made >= 0;
    made = endMixedRecruits(x, y, made, brought);
    mixedAiBuy = outer;
    if (sells && noBase) g->makeSpawnbooster(made);
    *commander = sells ? made : -1;
    return brought;
}

// @platform-split mixed_recruit_ai_buy: Windows points the two buy calls at hooks; Mac copied the buys into ai_move, so a step hook notes the commanders at their start and another adds the units where both copies end
#ifndef __APPLE__
static void mixedAiBuyTroops(int player, int offer, int x, int y) {
    startMixedRecruits(player, offer, 0);
    GAME_FN(void (*)(int, int, int, int), RVA_AI_BUY_TROOPS)(player, offer, x, y);
    endMixedRecruits(x, y, -1, 1);
}
static int mixedAiBuyCommander(int player, int offer, int x, int y) {
    if (startMixedRecruits(player, offer, 0)) {
        GAME_FN(void (*)(int, int, int, int), RVA_AI_BUY_TROOPS)(player, offer, x, y);
        return endMixedRecruits(x, y, -1, 1);
    }
    int commander = GAME_FN(int (*)(int, int, int, int), RVA_AI_BUY_COMMANDER)(player, offer, x, y);
    return endMixedRecruits(x, y, commander, commander >= 0);
}
static int installMixedAiBuys(void) {
    return pointCustomPlaneCall(RVA_AI_RECRUIT_TROOPS_CALL, RVA_AI_BUY_TROOPS, (void *)mixedAiBuyTroops, "mixed_ai_buy_troops") &&
           pointCustomPlaneCall(RVA_AI_RECRUIT_COMMANDER_CALL, RVA_AI_BUY_COMMANDER, (void *)mixedAiBuyCommander, "mixed_ai_buy_commander");
}
#else
static int mixedEntryOfFlags(int player, const unsigned char *flags) {
    if (player < 0 || player >= PLAYER_SLOTS) return -1;
    const unsigned char *first = playerSlotAddress(RVA_SHOP_OFFER_FLAGS, player, PLAYER_BLOCK_SIZE);
    size_t at = (size_t)(flags - first) / 4;
    return flags >= first && at < SHOP_OFFERS_MAX ? (int)at : -1;
}
static void mixedAiBuyStart(StepContext *ctx, const StepHook *hook) {
    (void)hook;
    int player = (int)ctx->x[19], entry = mixedEntryOfFlags(player, *(unsigned char *const *)(uintptr_t)(ctx->sp + FRAME_AI_RECRUIT_FLAGS_AT));
    startMixedRecruits(player, entry, 0);
    if (mixedAiBuy.offer && entrySellsCommander(player, entry)) noteCommandersBeforeBuy();
}
static void mixedAiBuyEnd(StepContext *ctx, const StepHook *hook) {
    (void)hook;
    int player = (int)ctx->x[19], entry = mixedEntryOfFlags(player, *(unsigned char *const *)(uintptr_t)(ctx->sp + FRAME_AI_RECRUIT_FLAGS_AT));
    if (!mixedAiBuy.offer) return;
    int x = *(const int *)(uintptr_t)(ctx->sp + FRAME_AI_RECRUIT_X), y = *(const int *)(uintptr_t)(ctx->sp + FRAME_AI_RECRUIT_Y);
    int sells = entrySellsCommander(player, entry), commander = sells ? commanderOfBuy(player, x, y) : -1, leftOut = mixedAiBuy.noBase;
    commander = endMixedRecruits(x, y, commander, !sells || commander >= 0);
    if (leftOut && entrySellsCommander(player, entry)) makeAiSpawnbooster(commander);
}
static int installMixedAiBuys(void) {
    static StepHook start = {.handler = mixedAiBuyStart}, end = {.handler = mixedAiBuyEnd};
    if (!gameCodeMatches) {
        writeLog("hook_skipped", "site=mixed_ai_buy reason=game_code_differs");
        return 0;
    }
    return putStepHookMac(RVA_AI_RECRUIT_BUY_START, &start, "mixed_ai_buy_start", 0) &&
           putStepHookMac(RVA_AI_RECRUIT_BUY_END, &end, "mixed_ai_buy_end", 0);
}
#endif

// ---- The Recruit screen ---------------------------------------------------------------------------
static char mixedRowName[TRANSLATED_SIZE], mixedRowHover[RECRUIT_ROW_HOVER_SIZE];
static int recruitOrderMarks(int player, int entry);
static void drawRecruitArrows(int entry, float pricesEnd, float columns, const char *hover);
static void recruitVariantsBeforeWait(void);
static int recruitScreenOpened(void);
static int recruitVariantsAfterWait(int id);
static int installRecruitOrderTest(void);
static int installRecruitNewWorld(void);

static const MixedOffer *mixedOfferOfRow(int entry) { return mixedOfferOfEntry(G32(RVA_ACTIVE_PLAYER), entry, 0); }

static int countMixedOfferUnits(const MixedOffer *o, int variant, int count) {
    if (mixedLeavesBaseOut(o, variant)) count = 0;
    for (int i = 0; i < o->count; i++)
        if (mixedUnitsIn(&o->units[i], variant)) count += o->units[i].count;
    return count;
}

static double measureUiText(const char *text, float size);
static double mixedRowTextWidth(const char *text) { return measureUiText(text, *(const float *)GAME_PTR(RVA_COLUMN_BASE)); }
static double (*mixedRowWidthOf)(const char *text) = mixedRowTextWidth;

static void fitMixedRowName(char *name, size_t size, double room) {
    double width = mixedRowWidthOf(name);
    if (width <= room || room <= 0) return;
    size_t len = strlen(name);
    if (len + sizeof "..." > size) len = size - sizeof "...";
    while (width > room && len > 1) {
        size_t fits = (size_t)((double)len * room / width);
        len = fits < len ? fits : len - 1;
        name[len] = 0;
        endAtWholeLetter(name, len + 1);
        len = strlen(name);
        strcpy(name + len, "...");
        width = mixedRowWidthOf(name);
    }
}

static double mixedRowRoom(float pricesEnd, float columns) {
    float first = pricesEnd - *(const float *)GAME_PTR(RVA_UI_TEXT_SCALE) * RECRUIT_ROW_PRICE_STEP * columns;
    return (double)(int)first - (double)*(const float *)GAME_PTR(RVA_SETUP_WIDTH_SCALE) * RECRUIT_ROW_NAME_X - RECRUIT_ROW_NAME_GAP;
}

static void writeMixedRowTexts(const MixedOffer *o, int variant, int count, int commander, const char *name, const char *hover, double room) {
    static char part[TRANSLATED_SIZE], own[TRANSLATED_SIZE], full[TRANSLATED_SIZE];
    translateText(name, own, sizeof own);
    snprintf(full, sizeof full, "%s", o->name[0] ? translateText(o->name, part, sizeof part) : own);
    snprintf(mixedRowName, sizeof mixedRowName, "%s", full);
    fitMixedRowName(mixedRowName, sizeof mixedRowName, room);
    size_t at = 0;
    if (variant >= 0) at = (size_t)snprintf(mixedRowHover, sizeof mixedRowHover, "%s (%s)\n", full, translateText(o->variants[variant], part, sizeof part));
    else if (strcmp(mixedRowName, full)) at = (size_t)snprintf(mixedRowHover, sizeof mixedRowHover, "%s\n", full);
    if (at < sizeof mixedRowHover) at += (size_t)snprintf(mixedRowHover + at, sizeof mixedRowHover - at, "%s%s", hover, hover[0] ? "\n" : "");
    int first = mixedLeavesBaseOut(o, variant);
    if (at < sizeof mixedRowHover && !first) at += (size_t)snprintf(mixedRowHover + at, sizeof mixedRowHover - at, commander ? "%.0d%s" : "%d %s", commander ? 0 : count, own);
    for (int i = 0; i < o->count && at < sizeof mixedRowHover; i++) {
        if (!mixedUnitsIn(&o->units[i], variant)) continue;
        at += (size_t)snprintf(mixedRowHover + at, sizeof mixedRowHover - at, "%s%d %s", first ? "" : "\n", o->units[i].count,
                               mixedCountNameOf(o->units[i].count, o->units[i].monster, 1, part));
        first = 0;
    }
    endAtWholeLetter(mixedRowHover, sizeof mixedRowHover);
}

static void drawMixedRow(const MixedOffer *o, int entry, int count, float pricesEnd, float columns, int marked, const char *name, const char *hover) {
    int player = G32(RVA_ACTIVE_PLAYER), arrows = o->variantCount > 1;
    writeMixedRowTexts(o, pickedRecruitVariant(player, entry, o), count, entrySellsCommander(player, entry), name, hover, mixedRowRoom(pricesEnd, columns + (marked || arrows ? 1 : 0)));
    if (arrows) drawRecruitArrows(entry, pricesEnd, columns, mixedRowHover);
}

static int mixedPictureOf(int number) {
    if (number < 0 || number >= tableRecords(TABLE_MONSTER)) return -1;
    int sprite = *(const int *)(monsterRecord(number) + (RVA_MONSTER_SPRITES - RVA_MONSTER_TABLE));
    return hasMonsterPicture(sprite) ? sprite : -1;
}

static int isNewMixedKind(const MixedUnits *u, const int *kinds, int count) {
    for (int k = 0; k < count; k++)
        if (kinds[k] == u->number) return 0;
    return mixedPictureOf(u->number) >= 0;
}

static int listMixedRowKinds(const MixedOffer *o, int variant, int lead, int kinds[MIXED_PICTURES_MAX]) {
    int count = 0, last = variant < 0 ? -1 : nextMixedUnits(o, -1, variant + 1);
    if (last >= 0 && mixedPictureOf(o->units[last].number) < 0) last = -1;
    if (mixedLeavesBaseOut(o, variant)) {
        for (int i = -1; count < MIXED_PICTURES_MAX - (last >= 0) && (i = nextMixedUnits(o, i, 0)) >= 0;)
            if (isNewMixedKind(&o->units[i], kinds, count)) kinds[count++] = o->units[i].number;
        for (int i = -1; variant >= 0 && count < MIXED_PICTURES_MAX && (i = nextMixedUnits(o, i, variant + 1)) >= 0;)
            if (isNewMixedKind(&o->units[i], kinds, count)) kinds[count++] = o->units[i].number;
        return count;
    }
    kinds[count++] = lead;
    if (last >= 0) kinds[count++] = o->units[last].number;
    for (int i = -1; count < MIXED_PICTURES_MAX && (i = nextMixedUnits(o, i, 0)) >= 0;)
        if (isNewMixedKind(&o->units[i], kinds, count)) kinds[count++] = o->units[i].number;
    if (last >= 0 && count > 2) {
        int shared = kinds[2];
        kinds[2] = kinds[1], kinds[1] = shared;
    }
    return count;
}

static int gameMixedFigureWidth(int sprite) {
    int figure = 0, height = 0;
    GAME_FN(int (*)(int, int, int), RVA_LOAD_SPRITE)(SPRITE_KIND_MONSTER, sprite, 4);
    GAME_FN(void (*)(int, int, int *, int *), RVA_SPRITE_FIGURE_SIZE)(SPRITE_KIND_MONSTER, sprite, &figure, &height);
    size_t at = (size_t)SPRITE_KIND_MONSTER * SPRITES_PER_KIND + (size_t)sprite;
    int wide = ((const short *)GAME_PTR(RVA_SPRITE_WIDTHS))[at], high = ((const short *)GAME_PTR(RVA_SPRITE_HEIGHTS))[at];
    const int *replaced = ((int *const *)GAME_PTR(RVA_SPRITE_REPLACED))[SPRITE_KIND_MONSTER];
    const char *path = replaced && replaced[sprite] >= 0 ? ((const char *const *)GAME_PTR(RVA_EXTERNAL_IMAGE_PATHS))[replaced[sprite]] : NULL;
    for (int x = wide - 1; path && 2 * (x + 1) - wide > figure; x--)
        for (int y = 0; y < high; y++) {
            int r = 0, g = 0, b = 0, a = 0;
            if (GAME_FN(int (*)(const char *, int, int, int *, int *, int *, int *, int), RVA_IMAGE_CACHE_SAMPLE)(path, x, y, &r, &g, &b, &a, 0) != 1 || !a || !(r | g | b)) continue;
            figure = 2 * (x + 1) - wide;
            break;
        }
    return figure < 1 || figure > wide ? wide : figure;
}
static int (*mixedFigureWidthOf)(int sprite) = gameMixedFigureWidth;
static int mixedFigureWidth(int sprite) {
    if (!mixedFigures[sprite]) mixedFigures[sprite] = (short)mixedFigureWidthOf(sprite);
    return mixedFigures[sprite];
}

static int placeMixedPictures(const float *widths, int count, float room, float middle, float *middles) {
    float total = 0, narrow = 0;
    for (int i = 0; i < count; i++) {
        total += widths[i];
        if (i) narrow += fminf(widths[i - 1], widths[i]);
    }
    float least = total - narrow * MIXED_PICTURE_OVERLAP;
    int size = least > room ? (int)ceilf(RECRUIT_ROW_PICTURE_SIZE * least / room) : RECRUIT_ROW_PICTURE_SIZE;
    float scale = (float)RECRUIT_ROW_PICTURE_SIZE / (float)size, over = fmaxf(total * scale - room, 0);
    float space = count > 1 ? fminf(fmaxf(room - total * scale, 0) / (float)(count - 1), MIXED_PICTURE_SPACE) : 0;
    float whole = total * scale - over + space * (float)(count - 1);
    float x = fmaxf(fminf(middle - whole / 2, room - whole), 0);
    for (int i = 0; i < count; i++) {
        if (i) x += space - over * fminf(widths[i - 1], widths[i]) / narrow;
        middles[i] = x + widths[i] * scale / 2;
        x += widths[i] * scale;
    }
    return size;
}

static struct {
    const MixedOffer *offer;
    int entry;
} mixedRowNow;

static void drawMixedPicture(int sprite, int size) {
#ifdef __APPLE__
    GAME_FN(void (*)(int, int, int, int), RVA_DRAW_SPRITE)(0, SPRITE_KIND_MONSTER, sprite, size);
#else
    GAME_FN(void (*)(int, int, int, int, int), RVA_DRAW_SPRITE)(0, SPRITE_KIND_MONSTER, sprite, 4, size);
#endif
}

static void drawMixedRowPictures(int sprite) {
    int kinds[MIXED_PICTURES_MAX], count = 0, player = G32(RVA_ACTIVE_PLAYER);
    const MixedOffer *o = mixedRowNow.offer;
    if (o) {
        int variant = pickedRecruitVariant(player, mixedRowNow.entry, o);
        count = listMixedRowKinds(o, variant, PSLOT32(RVA_SHOP_OFFERS + (size_t)mixedRowNow.entry * 4, player, PLAYER_BLOCK_SIZE), kinds);
        if (!count) return;
        if (mixedLeavesBaseOut(o, variant)) sprite = mixedPictureOf(kinds[0]);
    }
    if (count < 2) {
        drawMixedPicture(sprite, RECRUIT_ROW_PICTURE_SIZE);
        return;
    }
    float text = *(const float *)GAME_PTR(RVA_COLUMN_BASE), widths[MIXED_PICTURES_MAX], middles[MIXED_PICTURES_MAX];
    float room = RECRUIT_ROW_COUNT_X * *(const float *)GAME_PTR(RVA_SETUP_WIDTH_SCALE) - MIXED_PICTURES_LEFT - MIXED_PICTURES_RIGHT;
    int sprites[MIXED_PICTURES_MAX];
    for (int i = 0; i < count; i++) {
        sprites[i] = i ? mixedPictureOf(kinds[i]) : sprite;
        widths[i] = (float)mixedFigureWidth(sprites[i]) * text / RECRUIT_ROW_PICTURE_SIZE;
    }
    int size = placeMixedPictures(widths, count, room, RECRUIT_ROW_PICTURE_X + text / 2 - MIXED_PICTURES_LEFT, middles);
    for (int i = 0; i < count; i++) {
        columnX(MIXED_PICTURES_LEFT + middles[i] - text / 2);
        drawMixedPicture(sprites[i], size);
    }
}

// @platform-split mixed_recruit_row: Windows draws a row with one call, whose name, count and hover arguments the hook changes; Mac copied it into recruit_screen, so a step hook changes the count and a hook of the name's call the name and the frame's hover text; both point the picture's call at a hook
#ifndef __APPLE__
typedef uintptr_t (*RecruitRowFn)(uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t,
                                  uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t, uintptr_t);
static uintptr_t mixedRecruitRowHook(uintptr_t id, uintptr_t pricesEnd, uintptr_t prices, uintptr_t count, uintptr_t monster, uintptr_t name, uintptr_t a7, uintptr_t gold,
                                     uintptr_t a9, uintptr_t iron, uintptr_t c1, uintptr_t c2, uintptr_t c3, uintptr_t c4, uintptr_t hover, uintptr_t colour,
                                     uintptr_t repeats) {
    int entry = (int)id - RECRUIT_ROW_ID;
    const MixedOffer *o = (int)count > 0 ? mixedOfferOfRow(entry) : NULL;
    if ((int)repeats && !recruitOrderMarks(G32(RVA_ACTIVE_PLAYER), entry)) repeats = 0;
    mixedRowNow.offer = o, mixedRowNow.entry = entry;
    if (o) {
        drawMixedRow(o, entry, (int)count, (float)(int)pricesEnd, (float)(int)prices, (int)repeats, (const char *)name, (const char *)hover);
        name = (uintptr_t)mixedRowName, hover = (uintptr_t)mixedRowHover;
        count = (uintptr_t)countMixedOfferUnits(o, pickedRecruitVariant(G32(RVA_ACTIVE_PLAYER), entry, o), (int)count);
    }
    return GAME_FN(RecruitRowFn, RVA_RECRUIT_ROW)(id, pricesEnd, prices, count, monster, name, a7, gold, a9, iron, c1, c2, c3, c4, hover, colour, repeats);
}
static void mixedRowPictureHook(int id, int kind, int sprite, int flags, int size) {
    (void)id, (void)kind, (void)flags, (void)size;
    drawMixedRowPictures(sprite);
}
static int installMixedRecruitRow(void) {
    return pointCustomPlaneCall(RVA_RECRUIT_ROW_CALL, RVA_RECRUIT_ROW, (void *)mixedRecruitRowHook, "mixed_recruit_row") &&
           pointCustomPlaneCall(RVA_RECRUIT_ROW_PICTURE_CALL, RVA_DRAW_SPRITE, (void *)mixedRowPictureHook, "mixed_recruit_row_picture");
}
#else
static int mixedRowCount;
static float mixedRowPricesEnd, mixedRowColumns;
static int mixedRowMarked;

static void mixedRowCountRead(StepContext *ctx, const StepHook *hook) {
    (void)hook;
    float pricesWidth;
    int *noRepeat = (int *)(uintptr_t)(ctx->sp + FRAME_RECRUIT_ROW_NO_REPEAT);
    if (!(*noRepeat & 1) && !recruitOrderMarks(G32(RVA_ACTIVE_PLAYER), (int)ctx->x[21])) *noRepeat |= 1;
    mixedRowMarked = !(*noRepeat & 1);
    memcpy(&mixedRowPricesEnd, &ctx->q[8], sizeof mixedRowPricesEnd), memcpy(&pricesWidth, &ctx->q[10], sizeof pricesWidth);
    mixedRowColumns = pricesWidth / RECRUIT_ROW_PRICE_STEP;
    mixedRowCount = *(const int *)(uintptr_t)ctx->x[23];
    int entry = (int)ctx->x[21];
    const MixedOffer *o = mixedRowCount > 0 ? mixedOfferOfRow(entry) : NULL;
    mixedRowNow.offer = o, mixedRowNow.entry = entry;
    ctx->x[22] = (uint32_t)(o ? countMixedOfferUnits(o, pickedRecruitVariant(G32(RVA_ACTIVE_PLAYER), entry, o), mixedRowCount) : mixedRowCount);
}
static void mixedRowPictureHook(int id, int kind, int sprite, int size) {
    (void)id, (void)kind, (void)size;
    drawMixedRowPictures(sprite);
}
static void mixedRowNameHook(int id, float r, float g, float b, float a, const char *format, ...) {
    va_list args;
    va_start(args, format);
    char *hover = (char *)args + FRAME_RECRUIT_ROW_HOVER;
    const char *name = va_arg(args, const char *);
    va_end(args);
    const MixedOffer *o = mixedRowCount > 0 ? mixedOfferOfRow(id - RECRUIT_ROW_ID) : NULL;
    if (o) {
        drawMixedRow(o, id - RECRUIT_ROW_ID, mixedRowCount, mixedRowPricesEnd, mixedRowColumns, mixedRowMarked, name, hover);
        if (o->variantCount > 1) columnX(*(const float *)GAME_PTR(RVA_SETUP_WIDTH_SCALE) * (float)RECRUIT_ROW_NAME_X);
        name = mixedRowName;
        memcpy(hover, mixedRowHover, RECRUIT_ROW_HOVER_SIZE);
    }
    GAME_FN(void (*)(int, float, float, float, float, FMT_ARGS), RVA_BUTTON_CORE)(id, r, g, b, a, format, name);
}
static int installMixedRecruitRow(void) {
    static StepHook count = {.handler = mixedRowCountRead};
    if (!gameCodeMatches) {
        writeLog("hook_skipped", "site=mixed_recruit_row reason=game_code_differs");
        return 0;
    }
    return putStepHookMac(RVA_RECRUIT_ROW_COUNT_LOAD, &count, "mixed_recruit_row_count", 1) &&
           pointCustomPlaneCall(RVA_RECRUIT_ROW_NAME_CALL, RVA_BUTTON_CORE, (void *)mixedRowNameHook, "mixed_recruit_row_name") &&
           pointCustomPlaneCall(RVA_RECRUIT_ROW_PICTURE_CALL, RVA_DRAW_SPRITE, (void *)mixedRowPictureHook, "mixed_recruit_row_picture");
}
#endif

static int mixedCardEntry = -1;
static int (*nextMixedRecruitWait)(int a, int b);
static int mixedRecruitWaitHook(int a, int b) {
    if (recruitScreenOpened()) return 0;
    recruitVariantsBeforeWait();
    int id = recruitVariantsAfterWait(nextMixedRecruitWait(a, b)), entry = (id < 0 ? -id : id) - RECRUIT_ROW_ID;
    mixedCardEntry = entry >= 0 && entry < SHOP_OFFERS_MAX ? entry : -1;
    return id;
}

static u64 (*nextMixedStatsScreen)(u64, u64, u64, u64, u64, u64, u64, u64);
static void showMixedCard(int monster) {
    int player = G32(RVA_ACTIVE_PLAYER), unit = mixedCalls.unit(-1, -1, player, -2, monster);
    if (unit < 0 || unit >= UNIT_TABLE_MAX) return;
    G16(RVA_UNIT_KNOWN_SPELLS + (size_t)unit * UNIT_SIZE) = (short)-1;
    nextMixedStatsScreen((u64)(unsigned)unit, (u64)(unsigned)player, 0, 2, 0, 0, 0, 0);
    mixedCalls.remove(unit);
}
static u64 mixedStatsScreenHook(u64 a1, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6, u64 a7, u64 a8) {
    int entry = mixedCardEntry, monster = mixedUnitMonster((int)a1);
    mixedCardEntry = -1;
    const MixedOffer *o = entry >= 0 ? mixedOfferOfRow(entry) : NULL;
    if (o && monster != PSLOT32(RVA_SHOP_OFFERS + (size_t)entry * 4, G32(RVA_ACTIVE_PLAYER), PLAYER_BLOCK_SIZE)) o = NULL;
    int variant = o ? pickedRecruitVariant(G32(RVA_ACTIVE_PLAYER), entry, o) : -1;
    if (o && mixedLeavesBaseOut(o, variant)) monster = -1;
    u64 r = monster < 0 && o ? 0 : nextMixedStatsScreen(a1, a2, a3, a4, a5, a6, a7, a8);
    if (!o) return r;
    for (int i = 0; i < o->count; i++) {
        if (!mixedUnitsIn(&o->units[i], variant)) continue;
        int shown = monsterByName(o->units[i].monster), again = shown < 0 || shown == monster || monsterAbility(shown, MONSTER_ABILITY_UNIQUE) > 0;
        for (int k = 0; k < i && !again; k++) again = mixedUnitsIn(&o->units[k], variant) && shown == monsterByName(o->units[k].monster);
        if (!again) showMixedCard(shown);
    }
    return r;
}

static int installMixedCards(void) {
    WrapPlace outermost = {.layer = WRAP_LAYER_OUTERMOST, .gated = GATE_NONE};
    return insertWrap(SITE_UNIT_STATS_SCREEN, (void *)mixedStatsScreenHook, (void **)&nextMixedStatsScreen, outermost, "coe5se_mixed_recruits", NULL) &&
           insertWrap(SITE_RECRUIT_WAIT, (void *)mixedRecruitWaitHook, (void **)&nextMixedRecruitWait, outermost, "coe5se_mixed_recruits", NULL);
}

// ---- Installing ------------------------------------------------------------------------------------
static int installMixedRecruitHooks(void) {
    if (mixedRecruits.hooks) return mixedRecruits.hooks > 0;
    WrapPlace innermost = {.priority = INT_MIN, .gated = GATE_NONE};
    int buys = installShopOfferHooks() + insertWrap(SITE_RECRUIT_BUY, (void *)mixedRecruitBuyHook, (void **)&nextMixedRecruitBuy, innermost, "coe5se_mixed_recruits", NULL) +
               installMixedAiBuys();
    int row = installMixedRecruitRow();
    int cards = installMixedCards(), orders = installRecruitOrderTest() + installRecruitNewWorld();
    mixedRecruits.hooks = buys == 3 ? 1 : -1;
    writeInstallLogFields("mixed_recruit_hooks_installed", buys + row + cards + orders, 7, "buys=%d row=%d cards=%d orders=%d", buys, row, cards, orders);
    return mixedRecruits.hooks > 0;
}
