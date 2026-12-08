// ---- nomercs, classhero and clearclasshero: a class's hired offers and its random heroes ----------
#pragma once

#define CLASS_HEROES_TARGET 32

typedef struct {
    unsigned char record[CLASS_HERO_SIZE];
    int mod, line;
} ClassHero;

typedef struct {
    ClassHero *heroes;
    int count;
    int touched;
} ClassHeroList;

static unsigned char noMercsClasses[LAST_MOD_CLASS_SLOT + 1];
static ClassHeroList classHeroLists[LAST_MOD_CLASS_SLOT + 1];
static unsigned char *classHeroesBefore;
static int (*classHeroRandom)(int n);
static int readPlaneTerrain(const char **p, const char **why);

// ---- Reading the lines ----------------------------------------------------------------------------
static int classWordClass(const char *word, int mod) {
    int cls = G32(RVA_CLASS_CURRENT);
    if (cls >= 0 && cls < tableRecords(TABLE_CLASS_HEROES) && cls <= LAST_MOD_CLASS_SLOT) return cls;
    refuseC5mLine(word, spellModName(mod), "no_class", "line=%d", G32(RVA_MOD_LINE));
    return -1;
}

static void nomercsLine(const char *args, int mod, int level) {
    if (level != 2) return;
    int cls = classWordClass("nomercs", mod);
    if (cls < 0) return;
    const char *p = args;
    long long on = 1;
    if (!isLineEnd(p) && (!readSpellNumber(&p, &on) || !isLineEnd(p) || (on != 0 && on != 1))) {
        refuseC5mLine("nomercs", spellModName(mod), "bad_value", "line=%d text=%.40s", G32(RVA_MOD_LINE), args);
        return;
    }
    noMercsClasses[cls] = (unsigned char)on;
    if (on && !installShopOfferHooks()) refuseC5mLine("nomercs", spellModName(mod), "site_unavailable", "line=%d", G32(RVA_MOD_LINE));
}

static ClassHeroList *classHeroListOf(int cls) {
    ClassHeroList *l = &classHeroLists[cls];
    if (l->touched) return l;
    if (!l->heroes && !(l->heroes = calloc(CLASS_HEROES_TARGET, sizeof *l->heroes))) return NULL;
    const unsigned char *table = tableAddress(TABLE_CLASS_HEROES) + (size_t)cls * CLASS_HEROES_SIZE;
    l->count = 0;
    for (int i = 0; i < CLASS_HEROES_MAX && table[(size_t)i * CLASS_HERO_SIZE + CLASS_HERO_NAME]; i++) {
        memcpy(l->heroes[l->count].record, table + (size_t)i * CLASS_HERO_SIZE, CLASS_HERO_SIZE);
        l->heroes[l->count].mod = -1, l->heroes[l->count++].line = 0;
    }
    l->touched = 1;
    return l;
}

static void classheroLine(const char *args, int mod, int level) {
    if (level != 2) return;
    int cls = classWordClass("classhero", mod);
    if (cls < 0) return;
    const char *p = args, *why = NULL;
    char name[MONSTER_NAME_SIZE + 2];
    int len = readSpellQuoted(&p, name, sizeof name), terrains[2] = {-1, -1}, n = 0;
    if (len <= 0 || len >= MONSTER_NAME_SIZE) why = len == 0 || isLineEnd(args) ? "no_name" : "bad_name";
    while (!why && n < 2 && !isLineEnd(p)) terrains[n++] = readPlaneTerrain(&p, &why);
    if (!why && !isLineEnd(p)) why = "bad_value";
    if (why) {
        refuseC5mLine("classhero", spellModName(mod), why, "line=%d text=%.60s", G32(RVA_MOD_LINE), args);
        return;
    }
    ClassHeroList *l = classHeroListOf(cls);
    if (!l) {
        refuseC5mLine("classhero", spellModName(mod), "out_of_memory", "line=%d", G32(RVA_MOD_LINE));
        return;
    }
    if (l->count >= CLASS_HEROES_TARGET) {
        refuseC5mLine("classhero", spellModName(mod), "too_many_heroes", "line=%d class=%d max=%d", G32(RVA_MOD_LINE), cls, CLASS_HEROES_TARGET);
        return;
    }
    ClassHero *h = &l->heroes[l->count++];
    memset(h->record, 0, sizeof h->record);
    snprintf((char *)h->record + CLASS_HERO_NAME, MONSTER_NAME_SIZE, "%.47s", name);
    *(int *)(h->record + CLASS_HERO_TERRAIN) = terrains[0];
    *(int *)(h->record + CLASS_HERO_TERRAIN_2) = n == 1 ? terrains[0] : terrains[1];
    h->mod = mod, h->line = G32(RVA_MOD_LINE);
}

static void clearclassheroLine(const char *args, int mod, int level) {
    if (level != 2) return;
    int cls = classWordClass("clearclasshero", mod);
    if (cls < 0) return;
    if (!isLineEnd(args)) {
        refuseC5mLine("clearclasshero", spellModName(mod), "bad_value", "line=%d text=%.40s", G32(RVA_MOD_LINE), args);
        return;
    }
    ClassHeroList *l = classHeroListOf(cls);
    if (!l) refuseC5mLine("clearclasshero", spellModName(mod), "out_of_memory", "line=%d", G32(RVA_MOD_LINE));
    else l->count = 0;
}

// ---- The passes ------------------------------------------------------------------------------------
static void classWordsBeforePass(int level) {
    if (level != 2) return;
    memset(noMercsClasses, 0, sizeof noMercsClasses);
    for (int c = 0; c <= LAST_MOD_CLASS_SLOT; c++) classHeroLists[c].touched = 0, classHeroLists[c].count = 0;
    if (classHeroesBefore) memcpy(tableAddress(TABLE_CLASS_HEROES), classHeroesBefore, (size_t)tableRecords(TABLE_CLASS_HEROES) * CLASS_HEROES_SIZE);
}

static void writeClassHeroes(int cls, const ClassHero *first, int count) {
    unsigned char *table = tableAddress(TABLE_CLASS_HEROES) + (size_t)cls * CLASS_HEROES_SIZE;
    memset(table, 0, CLASS_HEROES_SIZE);
    for (int i = 0; i < count && i < CLASS_HEROES_MAX; i++) memcpy(table + (size_t)i * CLASS_HERO_SIZE, first[i].record, CLASS_HERO_SIZE);
    if (!count) *(int *)(table + CLASS_HERO_TERRAIN) = -1;
}

static int classHeroFound(const ClassHero *h) {
    const char *name = (const char *)h->record + CLASS_HERO_NAME;
    if (h->mod < 0) return 1;
    if (monsterByName(name) < 0) {
        refuseC5mLine("classhero", spellModName(h->mod), "unknown_monster", "line=%d monster=%.48s", h->line, name);
        return 0;
    }
    for (int t = 0; t < 2; t++) {
        int terrain = *(const int *)(h->record + (t ? CLASS_HERO_TERRAIN_2 : CLASS_HERO_TERRAIN));
        if (terrain > G32(RVA_LAST_TERRAIN)) {
            refuseC5mLine("classhero", spellModName(h->mod), "unknown_terrain", "line=%d terrain=%d", h->line, terrain);
            return 0;
        }
    }
    return 1;
}

static void classWordsAfterPass(int level) {
    if (level != 2) return;
    int records = tableRecords(TABLE_CLASS_HEROES);
    for (int c = 0; c <= LAST_MOD_CLASS_SLOT && c < records; c++) {
        ClassHeroList *l = &classHeroLists[c];
        if (!l->touched) continue;
        int kept = 0;
        for (int i = 0; i < l->count; i++)
            if (classHeroFound(&l->heroes[i])) l->heroes[kept++] = l->heroes[i];
        l->count = kept;
        if (l->count > CLASS_HEROES_MAX && !installShopOfferHooks()) {
            for (int i = CLASS_HEROES_MAX; i < l->count; i++)
                refuseC5mLine("classhero", spellModName(l->heroes[i].mod), "site_unavailable", "line=%d", l->heroes[i].line);
            l->count = CLASS_HEROES_MAX;
        }
        if (!classHeroesBefore) {
            size_t size = (size_t)records * CLASS_HEROES_SIZE;
            if (!(classHeroesBefore = malloc(size))) {
                writeLogError("class_heroes_skipped", "reason=out_of_memory");
                return;
            }
            memcpy(classHeroesBefore, tableAddress(TABLE_CLASS_HEROES), size);
        }
        writeClassHeroes(c, l->heroes, l->count);
        writeLog("class_heroes_set", "class=%d heroes=%d drawn=%d", c, l->count, l->count > CLASS_HEROES_MAX);
    }
}

// ---- Play ------------------------------------------------------------------------------------------
static int noMercsFor(int player) {
    if (player < 0 || player >= PLAYER_SLOTS) return 0;
    int cls = PSLOT16(RVA_SLOT_CLASS, player, 2);
    return cls >= 0 && cls <= LAST_MOD_CLASS_SLOT && noMercsClasses[cls];
}

static int noMercsTakesLine(const BuiltinOffer *o) {
    return o->rule != RULE_STDTROOPS && o->rule != RULE_STDTROOPS_ROLL && o->rule != RULE_SHIP && o->rule != RULE_ITEM;
}

static void drawClassHero(int player) {
    if (player < 0 || player >= PLAYER_SLOTS) return;
    int cls = PSLOT16(RVA_SLOT_CLASS, player, 2);
    if (cls < 0 || cls > LAST_MOD_CLASS_SLOT || cls >= tableRecords(TABLE_CLASS_HEROES)) return;
    const ClassHeroList *l = &classHeroLists[cls];
    if (!l->touched || l->count <= CLASS_HEROES_MAX) return;
    int pick = classHeroRandom(l->count);
    if (pick < 0 || pick >= l->count) pick = 0;
    writeClassHeroes(cls, &l->heroes[pick], 1);
    writeLog("class_hero_drawn", "player=%d class=%d hero=%.48s", player, cls, (const char *)l->heroes[pick].record + CLASS_HERO_NAME);
}

#ifdef __APPLE__
static void heroArrivalCopy(int player);
#endif
static void classHeroArrival(int player) {
    drawClassHero(player);
#ifdef __APPLE__
    heroArrivalCopy(player);
#else
    GAME_FN(void (*)(int), RVA_HERO_ARRIVAL)(player);
#endif
}

static void classWordsInit(void) {
    classHeroRandom = GAME_FN(int (*)(int), RVA_RANDOM);
    int words = apiAddModCommand("nomercs", nomercsLine) + apiAddModCommand("classhero", classheroLine) +
                apiAddModCommand("clearclasshero", clearclassheroLine);
    writeResultLog(words == 3, "class_words_installed", "words=%d of 3", words);
}
