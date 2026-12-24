#pragma once

#define NEWFACTION_WORD      "newfaction"
#define SELECTFACTION_WORD   "selectfaction"
#define CLEARFACTION_WORD    "clearfaction"
#define FACTION_NAME_SIZE    32
#define FACTION_LIKE_DEFAULT 24
#define FACTION_EARLIER_PASS 2
#define FACTION_FROM_SCRIPT  3
#define FACTION_MOD_SCRIPT   -2
#define FACTION_ACTIVE_ALWAYS 0
#define FACTION_ACTIVE_NEVER  -1
#define FACTION_GROUP_SIZE    160
#define FACTION_FUEL_SIZE     MONSTER_NAME_SIZE
#define FACTION_NEWS_SIZE     400
#define FACTION_AVOID_MAX     8
#define FACTION_TAKES_MAX     8
#define FACTION_UNIT_COUNT_MAX 1000
enum { FACTION_SITE_NONE, FACTION_SITE_OWN_CITADEL, FACTION_SITE_MONUMENT };
enum { FACTION_TERRAIN_ANY, FACTION_TERRAIN_MAGMA, FACTION_TERRAIN_ICE, FACTION_TERRAIN_WASTE };

typedef struct {
    int min, use, chance, terrain;
    char group[FACTION_GROUP_SIZE];
    int line;
    int mod;
} FactionSpawn;

typedef struct {
    char monster[MONSTER_NAME_SIZE], plane[PLANE_NAME_SIZE];
    int count, chance, terrain;
    int line;
    int mod;
    int planeOwnLine;
    const char *file;
} FactionUnits;

typedef struct {
    char plane[PLANE_NAME_SIZE];
    int terrain;
    int line, mod, planeOwnLine;
    const char *file;
} FactionTake;

enum { FACTION_LINE_HOME, FACTION_LINE_SPAWN_SITE, FACTION_LINE_FUEL, FACTION_LINE_MONUMENT, FACTION_LINE_EVENT, FACTION_LINE_SHIFT,
       FACTION_LINE_LOYALTY, FACTION_LINE_CARAVAN, FACTION_LINE_COUNT };

typedef struct {
    char name[FACTION_NAME_SIZE];
    char shownName[FACTION_NAME_SIZE];
    char mod[MOD_NAME_MAX];
    int like;
    float colour[3];
    int hasColour;
    int clearedColour;
    float scriptColour[3];
    int scriptHasColour;
    char home[PLANE_NAME_SIZE];
    int hasHome;
    int active, hasActive;
    int populate, hasPopulate;
    int wanderAs, hasWanderAs, wanderGate, hasWanderGate, tithe, hasTithe, worldEvents, hasWorldEvents;
    int conquestIndependent, hasConquest, statue, hasStatue;
    int spawnSite, hasSpawnSite;
    char spawnPlane[PLANE_NAME_SIZE];
    char fuel[FACTION_FUEL_SIZE];
    int hasFuel;
    FactionSpawn *spawns;
    int spawnCount, spawnRoom, hasSpawns;
    char monument[MONSTER_NAME_SIZE];
    int hasMonument, monumentRule, hasMonumentRule;
    int eventTurn, eventChance, eventTerrain, hasEvent;
    char shiftMonster[MONSTER_NAME_SIZE], loyaltyMonster[MONSTER_NAME_SIZE];
    int shiftPercent, shiftEach, hasShift, hasLoyalty;
    int gatherAbility, hasGather;
    int gatewayFuel, gatewayRuin, gatewayGate, gatewayExit, hasGateway;
    char gatewayNews[FACTION_NEWS_SIZE];
    int horrors, hasHorrors;
    char avoidName[FACTION_AVOID_MAX][FACTION_NAME_SIZE];
    int avoidPercent[FACTION_AVOID_MAX], avoidCount, hasAvoid;
    int caravanTurn, caravanChance, caravanTerrain, hasCaravan;
    char caravanPlane[PLANE_NAME_SIZE], caravanGroup[FACTION_GROUP_SIZE], caravanNews[FACTION_NEWS_SIZE];
    char eventPlane[PLANE_NAME_SIZE], eventUnfinished[MONSTER_NAME_SIZE], eventNews[FACTION_NEWS_SIZE];
    FactionUnits *units;
    int unitCount, unitRoom;
    FactionTake takes[FACTION_TAKES_MAX];
    int takeCount;
    int homeLine, spawnPlaneLine, eventPlaneLine, caravanPlaneLine, scriptLine;
    int lineMods[FACTION_LINE_COUNT];
    int planeOwnLines[FACTION_LINE_COUNT];
    const char *lineFiles[FACTION_LINE_COUNT];
    int fromPass;
    int scriptRestarting;
} Faction;

static Faction factions[FACTION_SLOT_TARGET];

static int growFactionList(void **list, int *room, int count, size_t size) {
    if (count < *room) return 1;
    int grown = *room ? *room * 2 : 8;
    void *p = grown > *room ? realloc(*list, (size_t)grown * size) : NULL;
    if (!p) return 0;
    *list = p, *room = grown;
    return 1;
}

static void freeFactionLists(Faction *f) {
    free(f->spawns);
    free(f->units);
    f->spawns = NULL, f->units = NULL;
    f->spawnCount = f->spawnRoom = f->unitCount = f->unitRoom = 0;
}
static int factionCount;

static const char *const FACTION_PRESET_NAMES[] = {"Independents", "Special Monsters", "Horrors", "Hades", "Inferno", "Celestial", "Empire"};
#define FACTION_PRESETS ((int)(sizeof FACTION_PRESET_NAMES / sizeof FACTION_PRESET_NAMES[0]))

static int factionPresetNamed(const char *name) {
    for (int i = 0; i < FACTION_PRESETS; i++)
        if (!strcasecmp(name, FACTION_PRESET_NAMES[i])) return 24 + i;
    return !strcasecmp(name, "Kingdom") ? 30 : -1;
}

static const char *factionPresetHome(int like) { return like == 28 ? "Inferno" : like == 27 ? "Hades" : like == 29 ? "Celestial Plane" : ""; }
static int factionPresetActive(int like) { return like == 28 ? 1 : like == 29 ? 2 : FACTION_ACTIVE_ALWAYS; }
static int factionPresetPopulate(int like) { return like == 24 || like == 26 || like == 27 || like == 28; }
static int factionPresetWander(int like) { return like == 24 || like == 27 || like == 28 || like == 29 ? like : -1; }
static int factionPresetSpawnSite(int like) { return like == 28 ? FACTION_SITE_OWN_CITADEL : like == 27 ? FACTION_SITE_MONUMENT : FACTION_SITE_NONE; }
static const char *const FACTION_SITE_WORDS[] = {"none", "owncitadel", "monument"};
static const char *const FACTION_TERRAIN_WORDS[] = {"magma", "ice", "waste"};

static const FactionSpawn INFERNO_SPAWNS[] = {
    {40, 40, 100, FACTION_TERRAIN_ANY, "c*Greater Devil & 1d3*Devil & 2d6*Hellhound & 2d6*Fiery Imp", 0, 0},
    {10, 10, 25, FACTION_TERRAIN_ANY, "c*Bone Devil & 1d4*Bone Imp & 1d6*Longdead", 0, 0},
    {10, 10, 100, FACTION_TERRAIN_MAGMA, "c*Devil & 1d6+1*Fiery Imp", 0, 0},
    {10, 10, 100, FACTION_TERRAIN_ICE, "c*Frost Fiend & 1d6+1*Ice Imp", 0, 0},
    {10, 10, 50, FACTION_TERRAIN_ANY, "c*Demon Knight & 1d4+1*Bloodsworn", 0, 0},
    {10, 10, 100, FACTION_TERRAIN_ANY, "c*Disease Demon & 1d3*Spine Devil", 0, 0},
};
static const FactionSpawn HADES_SPAWNS[] = {
    {30, 30, 100, FACTION_TERRAIN_ANY, "c*Wraith & 1d2*Ghost & 3d6*Shade & 2d4*Shade Beast & 3d6*Ghost Warrior", 0, 0},
    {20, 20, 25, FACTION_TERRAIN_ANY, "c*Tartarian Spirit & 1d4*Shade Beast", 0, 0},
    {10, 10, 50, FACTION_TERRAIN_ANY, "c*Bane Lord & 1d4*Bane", 0, 0},
    {10, 10, 25, FACTION_TERRAIN_ANY, "c*Wraith & 1d4*Umbral", 0, 0},
    {10, 10, 50, FACTION_TERRAIN_ANY, "c*Shade Mage & 2d4*Shade", 0, 0},
};
static const char *const HADES_MONUMENT_NEWS = "It is said that %s has started to construct the Monument of Hades. A construction that will draw "
                                               "the spirits of Hades to it and empower them to kill the living beings of Elysium. This "
                                               "construction must be stopped if Elysium is to survive.";
static const char *const INFERNO_GATEWAY_NEWS =
    "Infernal forces has managed to restore the gateway to Inferno by sacrificing a huge number of sinners there. Elysium risks getting "
    "overrun by devils and demons if this gateway isn't closed once again.";
static const char *const MERCHANT_CARAVAN_NEWS = "A wealthy merchant from a land across the sea is travelling through the country. He has recently "
                                                 "come ashore in %s.";
static void factionCaravanDefaults(Faction *f) {
    int merchants = f->like == 25;
    f->caravanTurn = merchants ? 12 : -1, f->caravanChance = 2, f->caravanTerrain = -93;
    f->caravanPlane[0] = f->caravanGroup[0] = 0;
    snprintf(f->caravanNews, sizeof f->caravanNews, "%s", merchants ? MERCHANT_CARAVAN_NEWS : "");
}

static void factionPresetMonumentEvent(Faction *f) {
    int hades = f->like == 27;
    f->eventTurn = hades ? 48 : -1, f->eventChance = 8, f->eventTerrain = 38;
    f->eventPlane[0] = 0;
    snprintf(f->eventUnfinished, sizeof f->eventUnfinished, "%s", hades ? "Unfinished Monument" : "");
    snprintf(f->eventNews, sizeof f->eventNews, "%s", hades ? HADES_MONUMENT_NEWS : "");
}

static void factionPresetSpawns(Faction *f) {
    const FactionSpawn *list = f->like == 28 ? INFERNO_SPAWNS : f->like == 27 ? HADES_SPAWNS : NULL;
    int count = f->like == 28 ? (int)(sizeof INFERNO_SPAWNS / sizeof INFERNO_SPAWNS[0])
              : f->like == 27 ? (int)(sizeof HADES_SPAWNS / sizeof HADES_SPAWNS[0]) : 0;
    f->spawnCount = 0;
    for (int i = 0; i < count && growFactionList((void **)&f->spawns, &f->spawnRoom, f->spawnCount, sizeof *f->spawns); i++)
        f->spawns[f->spawnCount++] = list[i];
}

static Faction *findFaction(const char *name) {
    for (int i = 0; i < factionCount; i++)
        if (!strcasecmp(factions[i].name, name)) return &factions[i];
    return NULL;
}

static int factionSlotOf(const Faction *f) { return PLAYER_SLOTS_GAME + (int)(f - factions); }

__attribute__((unused)) static int factionSlotNamed(const char *name) {
    const Faction *f = findFaction(name);
    return f ? factionSlotOf(f) : -1;
}

// ---- Each game's faction slots -------------------------------------------------------------------
static void resetFactionTurnState(void);
static void setUpFactionSlots(void) {
    resetFactionTurnState();
#ifdef __APPLE__
    // @platform-split faction_slots_reset: Mac's reset writes its 32 controllers, homes and plane caches with stores of 64 bytes; CoE5SE does the faction slots'
    for (int f = PLAYER_SLOTS_GAME; f < PLAYER_SLOTS_MOVED; f++) {
        short none = -1;
        memcpy(playerSlotAddress(RVA_SLOT_CONTROLLER, f, 2), &none, 2);
        memcpy(playerSlotAddress(RVA_PLAYER_HOME_X, f, 2), &none, 2);
        memcpy(playerSlotAddress(RVA_PLAYER_HOME_Y, f, 2), &none, 2);
        memset(playerSlotAddress(RVA_PLAYER_PLANE_SEEN, f, PLANE_RECORDS_GAME), 0xff, PLANE_RECORDS_GAME);
    }
    if (factionSquareSeen) {
        size_t entries = (size_t)FACTION_SQUARES * FACTION_SLOT_TARGET;
        memset(factionSquareSeen, 0, entries);
        memset(factionSquareTrueSeen, 0, entries);
        memset(factionSquareSeenMark, 0xff, entries);
        memset(factionSquareAiStrength, 0xff, entries * sizeof(int));
    }
#endif
    for (int i = 0; i < factionCount; i++) {
        const Faction *f = &factions[i];
        int slot = factionSlotOf(f);
        short controller = CONTROLLER_INDEPENDENT;
        memcpy(playerSlotAddress(RVA_SLOT_CONTROLLER, slot, 2), &controller, 2);
        unsigned char *block = playerSlotAddress(RVA_SLOT_NAME, slot, PLAYER_BLOCK_SIZE);
        memset(block, 0, FACTION_NAME_SIZE);
        const char *shown = f->shownName[0] ? f->shownName : f->name;
        memcpy(block, shown, strlen(shown));
        float colour[3];
        if (f->hasColour) memcpy(colour, f->colour, sizeof colour);
        else memcpy(colour, playerSlotAddress(RVA_PLAYER_COLOURS, f->clearedColour ? f->clearedColour : f->like, sizeof colour), sizeof colour);
        memcpy(playerSlotAddress(RVA_PLAYER_COLOURS, slot, sizeof colour), colour, sizeof colour);
        memcpy(block + (RVA_SLOT_COLOUR - RVA_SLOT_NAME), colour, sizeof colour);
    }
    writeLog("faction_slots_set_up", "factions=%d", factionCount);
}

typedef void (*ResetGameStateFn)(void);
static ResetGameStateFn gameResetGameState;

static int factionResetHookState;

static void resetGameStateHook(void) {
    gameResetGameState();
    if (factionResetHookState > 0) setUpFactionSlots();
    if (blessResetHookState > 0) clearBlessListAtReset();
}

static int gameResetHookState;
static int installGameResetHook(void) {
    if (!gameResetHookState) {
        void *target = gameBase + RVA_RESET_GAME_STATE;
        gameResetHookState = fanpatchHookCreate(target, (void *)resetGameStateHook, (void **)&gameResetGameState) && fanpatchHookEnable(target, 1) ? 1 : -1;
    }
    return gameResetHookState > 0;
}

static int installFactionResetHook(void) {
    if (!factionResetHookState) {
        factionResetHookState = installGameResetHook() ? 1 : -1;
        if (factionResetHookState < 0) writeLogError("faction_reset_hook_not_installed", "reason=entry_hook");
    }
    return factionResetHookState > 0;
}

static void markScriptFactionsRestarting(const char *mod) {
    for (int i = 0; i < factionCount; i++)
        if (factions[i].fromPass == FACTION_FROM_SCRIPT && !strcmp(factions[i].mod, mod)) factions[i].scriptRestarting = 1;
}

static void dropScriptFactions(const char *mod) {
    for (int i = 0; i < factionCount; i++)
        if (factions[i].fromPass == FACTION_FROM_SCRIPT && !strcmp(factions[i].mod, mod)) factions[i].fromPass = FACTION_EARLIER_PASS;
}

static void fillFactionFromPreset(Faction *f) {
    if (!f->hasHome) snprintf(f->home, sizeof f->home, "%s", factionPresetHome(f->like));
    if (!f->hasActive) f->active = factionPresetActive(f->like);
    if (!f->hasPopulate) f->populate = factionPresetPopulate(f->like);
    if (!f->hasWanderAs) f->wanderAs = factionPresetWander(f->like);
    if (!f->hasWanderGate) f->wanderGate = f->like == 24 || f->like == 28 || f->like == 29;
    if (!f->hasTithe) f->tithe = f->like != 29;
    if (!f->hasWorldEvents) f->worldEvents = f->like == 24;
    if (!f->hasConquest) f->conquestIndependent = f->like == 24;
    if (!f->hasStatue) f->statue = f->like == 30;
    if (!f->hasSpawnSite) f->spawnSite = factionPresetSpawnSite(f->like);
    if (!f->hasFuel) snprintf(f->fuel, sizeof f->fuel, "%s", f->like == 28 ? "Sinner" : f->like == 27 ? "Dispossessed Spirit" : "");
    if (!f->hasSpawns) factionPresetSpawns(f);
    if (!f->hasMonument) snprintf(f->monument, sizeof f->monument, "%s", f->like == 27 ? "Monument of Hades" : "");
    if (!f->hasMonumentRule) f->monumentRule = f->like == 27;
    if (!f->hasEvent) factionPresetMonumentEvent(f);
    if (!f->hasShift) {
        snprintf(f->shiftMonster, sizeof f->shiftMonster, "%s", f->like == 27 ? "Dispossessed Spirit" : "");
        f->shiftPercent = 8, f->shiftEach = 50;
    }
    if (!f->hasLoyalty) snprintf(f->loyaltyMonster, sizeof f->loyaltyMonster, "%s", f->like == 27 ? "Dispossessed Spirit" : "");
    if (!f->hasGather) f->gatherAbility = f->like == 28 ? ABILITY_SINNER_CARRIER : 0;
    if (!f->hasCaravan) factionCaravanDefaults(f);
    if (!f->hasHorrors) f->horrors = f->like == 26;
    if (!f->hasAvoid) {
        f->avoidCount = f->like == 24;
        if (f->avoidCount) snprintf(f->avoidName[0], sizeof f->avoidName[0], "Kingdom"), f->avoidPercent[0] = 25;
    }
    if (!f->hasGateway) {
        int inferno = f->like == 28;
        f->gatewayFuel = inferno ? 99 : 0, f->gatewayRuin = TERRAIN_DESTROYED_GATEWAY, f->gatewayGate = TERRAIN_INFERNO_GATEWAY;
        f->gatewayExit = TERRAIN_INFERNO_GATEWAY_EXIT;
        snprintf(f->gatewayNews, sizeof f->gatewayNews, "%s", inferno ? INFERNO_GATEWAY_NEWS : "");
    }
}

static void takeFactionDraft(Faction *f, Faction *draft) {
    freeFactionLists(f);
    *f = *draft;
    draft->spawns = NULL, draft->units = NULL;
    draft->spawnCount = draft->spawnRoom = draft->unitCount = draft->unitRoom = 0;
}

static int factionKeepsName(const Faction *f, const char *mod, int byScript) {
    if (!byScript && f->fromPass != FACTION_FROM_SCRIPT) return 0;
    return (f->fromPass != FACTION_EARLIER_PASS && !f->scriptRestarting) || strcmp(f->mod, mod);
}

static const char *declareFaction(const char *mod, int line, Faction *draft) {
    const char *name = draft->name;
    if (!textDraws(name, strlen(name)) || strlen(name) >= FACTION_NAME_SIZE) return "bad_name";
    if (factionPresetNamed(name) >= 0) return "name_taken";
    Faction *again = findFaction(name);
    if (again && factionKeepsName(again, mod, !line)) return "name_taken";
    if (!again && factionCount >= FACTION_SLOT_TARGET) return "too_many_factions";
    if (!ensureFactionSlots()) return "faction_slots_not_ready";
    if (!installFactionResetHook() || !installSaveMagicHooks()) return "hooks_not_installed";
    if (!again) memset(&factions[factionCount], 0, sizeof factions[0]);
    if (again && again->fromPass == 1 && strcmp(again->mod, mod)) writeLog("faction_replaced", "name=%s mod=%s by=%s line=%d", name, again->mod, mod, line);
    Faction *f = again ? again : &factions[factionCount++];
    takeFactionDraft(f, draft);
    snprintf(f->mod, sizeof f->mod, "%s", mod);
    fillFactionFromPreset(f);
    f->fromPass = 1;
    writeLog("faction_declared", "mod=%s name=%s slot=%d like=%s colour=%d home=%s active=%d populate=%d", mod, name, factionSlotOf(f),
             FACTION_PRESET_NAMES[f->like - 24], f->hasColour, f->home[0] ? f->home : "-", f->active, f->populate);
    return NULL;
}

static void changeFaction(const char *mod, Faction *draft) {
    Faction *f = findFaction(draft->name);
    if (!f) return;
    takeFactionDraft(f, draft);
    fillFactionFromPreset(f);
    writeLog("faction_changed", "mod=%s name=%s of=%s slot=%d like=%s shown=%s home=%s active=%d spawns=%d units=%d", mod, f->name, f->mod, factionSlotOf(f),
             FACTION_PRESET_NAMES[f->like - 24], f->shownName[0] ? f->shownName : f->name, f->home[0] ? f->home : "-", f->active, f->spawnCount, f->unitCount);
}

// ---- The newfaction and selectfaction blocks -----------------------------------------------------
static struct {
    int open, refused, mod, line;
    int selected;
    int earlierSpawns;
    int presetSpawns;
    int populateLine, likeLine;
    unsigned int fileId;
    Faction draft;
} factionBlock;

enum { FACTION_TAIL_NONE, FACTION_TAIL_REFUSED, FACTION_TAIL_UNITS, FACTION_TAIL_TAKE, FACTION_TAIL_SITE, FACTION_TAIL_GATEWAY, FACTION_TAIL_EVENT,
       FACTION_TAIL_CARAVAN };
typedef struct {
    int hasSite, site, planeLine, mod, planeOwnLine;
    const char *file;
    char plane[PLANE_NAME_SIZE];
} FactionSite;
static struct {
    int kind, set, line;
    char text[64];
    int turn, chance, terrain;
    char name[FACTION_GROUP_SIZE + 2], news[FACTION_NEWS_SIZE + 2];
    FactionSite before;
} factionTail;

static const char *const FACTION_BLOCK_WORDS[] = {CLEARFACTION_WORD, "factionname", "factionlike", "factioncolor", "factionhome", "factionactive", "factionpopulate", "factionwander",
                                                   "factionwandergate", "factiontithe", "factionworldevents", "factionconquest", "factionstatue",
                                                   "factionspawnsite", "factionfuel", "factionspawn", "factionmonument",
                                                   "factionmonumentrule", "factionmonumentevent", "factionplaneshift", "factionloyalty",
                                                   "factiongather", "factiongateway", "factioncaravan",
                                                   "factionhorrors", "factionavoid", "factionunits", "factionpopulateterrain", "factionplane", "factionnews"};

static int isFactionBlockWord(const char *line, size_t len) {
    for (size_t i = 0; i < sizeof FACTION_BLOCK_WORDS / sizeof FACTION_BLOCK_WORDS[0]; i++)
        if (spellWordIs(line, len, FACTION_BLOCK_WORDS[i])) return 1;
    return 0;
}

static const char *addFactionMod, *addFactionFieldNow;

static PRINTF_FORMAT(4, 5) void refuseFactionLine(const char *word, int mod, const char *reason, const char *fmt, ...) {
    char details[300];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(details, sizeof details, fmt, ap);
    va_end(ap);
    if (mod == FACTION_MOD_SCRIPT && addFactionMod) {
        factionBlock.refused = 1;
        refuseLuaCall(addFactionMod, "coe5.addFaction", reason, "field=%s %s", addFactionFieldNow, details);
        return;
    }
    refuseC5mLine(word, spellModName(mod), reason, "line=%d %s", G32(RVA_MOD_LINE), details);
}

static int factionBlockTakes(const char *word, int mod, int level) {
    if (level != 2) return 0;
    if (!factionBlock.open || factionBlock.mod != mod) {
        refuseFactionLine(word, mod, "no_faction_block", "faction=-");
        return 0;
    }
    return !factionBlock.refused;
}

static int factionPopulatesGamePlane(const Faction *d) {
    return d->hasPopulate && d->populate && vanillaPlaneNamed(d->hasHome ? d->home : factionPresetHome(d->like)) >= 0;
}

static int factionDraftSpawnSite(const Faction *d) { return d->hasSpawnSite ? d->spawnSite : factionPresetSpawnSite(d->like); }

static int factionSpawnTerrainDead(const Faction *d, const FactionSpawn *s) {
    return s->terrain != FACTION_TERRAIN_ANY && factionDraftSpawnSite(d) != FACTION_SITE_OWN_CITADEL;
}

static const char *factionSpawnSiteDead(const Faction *d, const FactionSpawn *s) {
    int site = factionDraftSpawnSite(d);
    if (site == FACTION_SITE_NONE) return s->terrain == FACTION_TERRAIN_ANY ? "no_spawn_site" : NULL;
    if (site == FACTION_SITE_OWN_CITADEL) {
        if (!(d->hasHome ? d->home : factionPresetHome(d->like))[0]) return "owncitadel_needs_home";
        return (d->hasActive ? d->active : factionPresetActive(d->like)) == FACTION_ACTIVE_NEVER ? "never_active" : NULL;
    }
    if (s->terrain != FACTION_TERRAIN_ANY) return NULL;
    return (d->hasMonument ? d->monument[0] != 0 : d->like == 27) ? NULL : "no_monument";
}

static void closeFactionTail(void);
static void finishFactionBlock(void) {
    if (!factionBlock.open) return;
    closeFactionTail();
    factionBlock.open = 0;
    if (factionBlock.refused) return;
    const char *mod = spellModName(factionBlock.mod);
    Faction *d = &factionBlock.draft;
    const Faction *selected = factionBlock.selected ? findFaction(d->name) : NULL;
    const char *cause = selected && strcmp(selected->mod, mod) ? selected->mod : "-";
    if (factionPopulatesGamePlane(d)) {
        const char *word = factionBlock.populateLine ? "factionpopulate" : d->hasHome ? "factionhome" : "factionlike";
        int line = factionBlock.populateLine ? factionBlock.populateLine : d->hasHome ? d->homeLine : factionBlock.likeLine;
        refuseC5mLine(word, mod, "game_plane", "line=%d faction=%s home=%s populate=off cause=%s", line, d->name, d->hasHome ? d->home : factionPresetHome(d->like), cause);
        d->populate = 0;
    }
    int kept = factionBlock.earlierSpawns;
    for (int i = kept; d->hasSpawns && i < d->spawnCount; i++) {
        const FactionSpawn *spawn = &d->spawns[i];
        if (factionSpawnTerrainDead(d, spawn)) {
            refuseC5mLine("factionspawn", mod, "terrain_needs_owncitadel", "line=%d faction=%s terrain=%s site=%s cause=%s", spawn->line, d->name,
                          FACTION_TERRAIN_WORDS[spawn->terrain - FACTION_TERRAIN_MAGMA], FACTION_SITE_WORDS[factionDraftSpawnSite(d)], cause);
            continue;
        }
        const char *dead = factionSpawnSiteDead(d, spawn);
        if (dead) {
            refuseC5mLine("factionspawn", mod, dead, "line=%d faction=%s site=%s cause=%s", spawn->line, d->name, FACTION_SITE_WORDS[factionDraftSpawnSite(d)], cause);
            continue;
        }
        d->spawns[kept++] = *spawn;
    }
    if (d->hasSpawns) d->spawnCount = kept;
    if (!kept && factionBlock.presetSpawns) d->hasSpawns = 0;
    if (factionBlock.selected) {
        changeFaction(mod, d);
        return;
    }
    const char *reason = declareFaction(mod, factionBlock.line, &factionBlock.draft);
    if (!reason) return;
    const Faction *holder = strcmp(reason, "name_taken") ? NULL : findFaction(factionBlock.draft.name);
    refuseC5mLine(NEWFACTION_WORD, mod, reason, "line=%d name=%s cause=%s", factionBlock.line, factionBlock.draft.name, holder && strcmp(holder->mod, mod) ? holder->mod : "-");
}

static void openFactionBlock(int mod) {
    finishSpellBlock();
    finishPlaneBlock();
    finishFactionBlock();
    clearParserCurrentRecords();
    freeFactionLists(&factionBlock.draft);
    memset(&factionBlock, 0, sizeof factionBlock);
    factionTail.kind = FACTION_TAIL_NONE;
    factionBlock.open = 1, factionBlock.mod = mod, factionBlock.line = G32(RVA_MOD_LINE), factionBlock.fileId = modFileNow();
    factionBlock.draft.like = FACTION_LIKE_DEFAULT, factionBlock.presetSpawns = 1;
}

static void newfactionLine(const char *args, int mod, int level) {
    if (level != 2) return;
    openFactionBlock(mod);
    const char *p = args;
    char name[FACTION_NAME_SIZE + 2];
    int len = readSpellQuoted(&p, name, sizeof name);
    const char *reason = mod < 0 || mod > G32(RVA_MOD_LAST_INDEX) ? "not_in_a_mod"
                       : len <= 0                                 ? "no_name"
                       : len >= FACTION_NAME_SIZE                 ? "name_too_long"
                       : NULL;
    if (reason) {
        factionBlock.refused = 1;
        refuseFactionLine(NEWFACTION_WORD, mod, reason, "text=%.60s", args);
        return;
    }
    snprintf(factionBlock.draft.name, sizeof factionBlock.draft.name, "%.*s", FACTION_NAME_SIZE - 1, name);
}

static int copyFactionToDraft(Faction *draft, const Faction *f) {
    *draft = *f;
    draft->spawns = NULL, draft->units = NULL;
    draft->spawnCount = draft->spawnRoom = draft->unitCount = draft->unitRoom = 0;
    for (int i = 0; f->hasSpawns && i < f->spawnCount; i++) {
        if (!growFactionList((void **)&draft->spawns, &draft->spawnRoom, draft->spawnCount, sizeof *draft->spawns)) return 0;
        draft->spawns[draft->spawnCount++] = f->spawns[i];
    }
    for (int i = 0; i < f->unitCount; i++) {
        if (!growFactionList((void **)&draft->units, &draft->unitRoom, draft->unitCount, sizeof *draft->units)) return 0;
        draft->units[draft->unitCount++] = f->units[i];
    }
    return 1;
}

static void selectfactionLine(const char *args, int mod, int level) {
    if (level != 2) return;
    openFactionBlock(mod);
    const char *p = args;
    char name[FACTION_NAME_SIZE + 2];
    int len = readSpellQuoted(&p, name, sizeof name);
    const Faction *f = len > 0 && len < FACTION_NAME_SIZE ? findFaction(name) : NULL;
    const char *reason = mod < 0 || mod > G32(RVA_MOD_LAST_INDEX)    ? "not_in_a_mod"
                       : len <= 0                                    ? "no_name"
                       : len >= FACTION_NAME_SIZE                    ? "name_too_long"
                       : !isLineEnd(p)                               ? "bad_value"
                       : factionPresetNamed(name) >= 0               ? "vanilla_faction"
                       : !f || f->fromPass == FACTION_EARLIER_PASS   ? "unknown_faction"
                       : f->fromPass == FACTION_FROM_SCRIPT          ? "script_faction"
                       : !copyFactionToDraft(&factionBlock.draft, f) ? "out_of_memory"
                       : NULL;
    if (reason) {
        factionBlock.refused = 1;
        refuseFactionLine(SELECTFACTION_WORD, mod, reason, "text=%.60s", args);
        return;
    }
    factionBlock.selected = 1;
    factionBlock.earlierSpawns = factionBlock.draft.spawnCount;
    factionBlock.presetSpawns = !factionBlock.draft.hasSpawns;
}

static void clearfactionLine(const char *args, int mod, int level) {
    if (!factionBlockTakes(CLEARFACTION_WORD, mod, level)) return;
    Faction *d = &factionBlock.draft;
    if (!isLineEnd(args)) {
        refuseFactionLine(CLEARFACTION_WORD, mod, "bad_value", "faction=%s text=%.40s", d->name, args);
        return;
    }
    freeFactionLists(d);
    Faction kept = *d;
    memset(d, 0, sizeof *d);
    memcpy(d->name, kept.name, sizeof d->name);
    memcpy(d->shownName, kept.shownName, sizeof d->shownName);
    memcpy(d->mod, kept.mod, sizeof d->mod);
    memcpy(d->colour, kept.colour, sizeof d->colour);
    d->hasColour = kept.hasColour, d->clearedColour = kept.hasColour ? 0 : kept.clearedColour ? kept.clearedColour : kept.like;
    d->like = FACTION_LIKE_DEFAULT, d->fromPass = kept.fromPass;
    factionBlock.earlierSpawns = factionBlock.populateLine = factionBlock.likeLine = 0;
    factionBlock.presetSpawns = 1;
}

static void factionnameLine(const char *args, int mod, int level) {
    if (!factionBlockTakes("factionname", mod, level)) return;
    const char *p = args;
    char name[FACTION_NAME_SIZE + 2];
    int len = readSpellQuoted(&p, name, sizeof name);
    const char *reason = len <= 0                       ? "no_name"
                       : len >= FACTION_NAME_SIZE       ? "name_too_long"
                       : !isLineEnd(p)                  ? "bad_value"
                       : !textDraws(name, strlen(name)) ? "bad_name"
                       : NULL;
    if (reason) {
        refuseFactionLine("factionname", mod, reason, "faction=%s text=%.60s", factionBlock.draft.name, args);
        return;
    }
    snprintf(factionBlock.draft.shownName, sizeof factionBlock.draft.shownName, "%.*s", FACTION_NAME_SIZE - 1, name);
}

static void factionlikeLine(const char *args, int mod, int level) {
    if (!factionBlockTakes("factionlike", mod, level)) return;
    const char *p = args;
    char name[FACTION_NAME_SIZE + 2];
    int len = readSpellQuoted(&p, name, sizeof name);
    int like = len > 0 && len < FACTION_NAME_SIZE ? factionPresetNamed(name) : -1;
    if (like < 0) {
        refuseFactionLine("factionlike", mod, len <= 0 ? "no_name" : "unknown_preset", "faction=%s text=%.40s", factionBlock.draft.name, args);
        return;
    }
    factionBlock.draft.like = like, factionBlock.likeLine = G32(RVA_MOD_LINE);
}

static void factioncolorLine(const char *args, int mod, int level) {
    if (!factionBlockTakes("factioncolor", mod, level)) return;
    const char *p = args;
    long long c[3];
    for (int i = 0; i < 3; i++)
        if (!readSpellNumber(&p, &c[i]) || c[i] < 0 || c[i] > 255) {
            refuseFactionLine("factioncolor", mod, "bad_colour", "faction=%s text=%.40s", factionBlock.draft.name, args);
            return;
        }
    for (int i = 0; i < 3; i++) factionBlock.draft.colour[i] = (float)c[i] / 255.0f;
    factionBlock.draft.hasColour = 1;
}

static const char *keepModFilePath(void) {
    static char **paths;
    static int count, capacity;
    const char *now = (const char *)GAME_PTR(RVA_EVENT_FILE);
    for (int i = 0; i < count; i++)
        if (!strcmp(paths[i], now)) return paths[i];
    char *kept = growList((void **)&paths, &capacity, count + 1, sizeof *paths) ? strdup(now) : NULL;
    if (!kept) return "";
    return paths[count++] = kept;
}

static int factionPlaneLine(const char *plane, int mod, const char **file) {
    *file = NULL;
    if (!plane[0] || mod == FACTION_MOD_SCRIPT) return 0;
    *file = keepModFilePath();
    return G32(RVA_MOD_LINE);
}

static void factionhomeLine(const char *args, int mod, int level) {
    if (!factionBlockTakes("factionhome", mod, level)) return;
    const char *p = args;
    char name[PLANE_NAME_SIZE + 2];
    int len = readSpellQuoted(&p, name, sizeof name);
    if (len <= 0 || len >= PLANE_NAME_SIZE) {
        refuseFactionLine("factionhome", mod, len <= 0 ? "no_name" : "name_too_long", "faction=%s text=%.40s", factionBlock.draft.name, args);
        return;
    }
    snprintf(factionBlock.draft.home, sizeof factionBlock.draft.home, "%.*s", (int)(sizeof factionBlock.draft.home) - 1, name);
    factionBlock.draft.hasHome = 1, factionBlock.draft.homeLine = factionPlaneLine(factionBlock.draft.home, mod, &factionBlock.draft.lineFiles[FACTION_LINE_HOME]);
    factionBlock.draft.lineMods[FACTION_LINE_HOME] = mod;
}

static void factionactiveLine(const char *args, int mod, int level) {
    if (!factionBlockTakes("factionactive", mod, level)) return;
    const char *p = args;
    while (*p == ' ' || *p == '\t') p++;
    long long n = 0;
    int active;
    size_t word = strcspn(p, " \t\r\n");
    if (word == 6 && !strncasecmp(p, "always", 6)) active = FACTION_ACTIVE_ALWAYS;
    else if (word == 5 && !strncasecmp(p, "never", 5)) active = FACTION_ACTIVE_NEVER;
    else if (word == 7 && !strncasecmp(p, "portals", 7) && (p += 7, readSpellNumber(&p, &n)) && n >= 1 && n <= 1000) active = (int)n;
    else {
        refuseFactionLine("factionactive", mod, "bad_value", "faction=%s text=%.40s", factionBlock.draft.name, args);
        return;
    }
    factionBlock.draft.active = active, factionBlock.draft.hasActive = 1;
}

static int factionWordChoice(const char *args, const char *const *words, int count) {
    const char *p = args;
    while (*p == ' ' || *p == '\t') p++;
    size_t length = strcspn(p, " \t\r\n");
    for (int i = 0; i < count; i++)
        if (strlen(words[i]) == length && !strncasecmp(p, words[i], length)) return i;
    return -1;
}

static int factionOnOffLine(const char *word, const char *args, int mod, int level) {
    static const char *const OFF_ON[] = {"off", "on"};
    if (!factionBlockTakes(word, mod, level)) return -1;
    int on = factionWordChoice(args, OFF_ON, 2);
    if (on < 0) refuseFactionLine(word, mod, "bad_value", "faction=%s text=%.40s", factionBlock.draft.name, args);
    return on;
}

static void factionpopulateLine(const char *args, int mod, int level) {
    int on = factionOnOffLine("factionpopulate", args, mod, level);
    if (on >= 0) factionBlock.draft.populate = on, factionBlock.draft.hasPopulate = 1, factionBlock.populateLine = G32(RVA_MOD_LINE);
}

static void factionwanderLine(const char *args, int mod, int level) {
    static const char *const WORDS[] = {"wander", "indwander", "infwander", "hadeswander", "celwander"};
    static const int SLOTS[] = {-1, 24, 28, 27, 29};
    if (!factionBlockTakes("factionwander", mod, level)) return;
    const char *p = args;
    char word[16];
    int len = readSpellQuoted(&p, word, sizeof word), i = len > 0 ? factionWordChoice(word, WORDS, 5) : -1;
    if (i < 0) {
        refuseFactionLine("factionwander", mod, len <= 0 ? "no_name" : "unknown_word", "faction=%s text=%.40s", factionBlock.draft.name, args);
        return;
    }
    factionBlock.draft.wanderAs = SLOTS[i], factionBlock.draft.hasWanderAs = 1;
}

static void factionwandergateLine(const char *args, int mod, int level) {
    int on = factionOnOffLine("factionwandergate", args, mod, level);
    if (on >= 0) factionBlock.draft.wanderGate = on, factionBlock.draft.hasWanderGate = 1;
}

static void factiontitheLine(const char *args, int mod, int level) {
    int on = factionOnOffLine("factiontithe", args, mod, level);
    if (on >= 0) factionBlock.draft.tithe = on, factionBlock.draft.hasTithe = 1;
}

static void factionworldeventsLine(const char *args, int mod, int level) {
    int on = factionOnOffLine("factionworldevents", args, mod, level);
    if (on >= 0) factionBlock.draft.worldEvents = on, factionBlock.draft.hasWorldEvents = 1;
}

static void factionconquestLine(const char *args, int mod, int level) {
    static const char *const WORDS[] = {"normal", "independent"};
    if (!factionBlockTakes("factionconquest", mod, level)) return;
    int i = factionWordChoice(args, WORDS, 2);
    if (i < 0) {
        refuseFactionLine("factionconquest", mod, "bad_value", "faction=%s text=%.40s", factionBlock.draft.name, args);
        return;
    }
    factionBlock.draft.conquestIndependent = i, factionBlock.draft.hasConquest = 1;
}

static void factionstatueLine(const char *args, int mod, int level) {
    int on = factionOnOffLine("factionstatue", args, mod, level);
    if (on >= 0) factionBlock.draft.statue = on, factionBlock.draft.hasStatue = 1;
}

static void openFactionTail(int kind, int set, const char *args) {
    factionTail.kind = kind, factionTail.set = set, factionTail.line = G32(RVA_MOD_LINE), factionTail.news[0] = 0;
    snprintf(factionTail.text, sizeof factionTail.text, "%.63s", args);
}

static void factionspawnsiteLine(const char *args, int mod, int level) {
    if (!factionBlockTakes("factionspawnsite", mod, level)) return;
    int site = factionWordChoice(args, FACTION_SITE_WORDS, 3);
    char plane[PLANE_NAME_SIZE + 2] = "";
    if (site == FACTION_SITE_MONUMENT) {
        const char *p = args;
        while (*p == ' ' || *p == '\t') p++;
        p += strlen("monument");
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '"') {
            int len = readSpellQuoted(&p, plane, sizeof plane);
            if (len <= 0 || len >= PLANE_NAME_SIZE) site = -1;
        }
    }
    if (site < 0) {
        factionTail.kind = FACTION_TAIL_REFUSED;
        refuseFactionLine("factionspawnsite", mod, "bad_value", "faction=%s text=%.40s", factionBlock.draft.name, args);
        return;
    }
    if (site == FACTION_SITE_MONUMENT) {
        const Faction *d = &factionBlock.draft;
        factionTail.before = (FactionSite){d->hasSpawnSite, d->spawnSite, d->spawnPlaneLine, d->lineMods[FACTION_LINE_SPAWN_SITE],
                                           d->planeOwnLines[FACTION_LINE_SPAWN_SITE], d->lineFiles[FACTION_LINE_SPAWN_SITE], ""};
        memcpy(factionTail.before.plane, d->spawnPlane, sizeof factionTail.before.plane);
        openFactionTail(FACTION_TAIL_SITE, 1, args);
    }
    factionBlock.draft.spawnSite = site, factionBlock.draft.hasSpawnSite = 1;
    snprintf(factionBlock.draft.spawnPlane, sizeof factionBlock.draft.spawnPlane, "%s", plane);
    factionBlock.draft.spawnPlaneLine = factionPlaneLine(factionBlock.draft.spawnPlane, mod, &factionBlock.draft.lineFiles[FACTION_LINE_SPAWN_SITE]);
    factionBlock.draft.lineMods[FACTION_LINE_SPAWN_SITE] = mod, factionBlock.draft.planeOwnLines[FACTION_LINE_SPAWN_SITE] = 0;
}

static void factionfuelLine(const char *args, int mod, int level) {
    if (!factionBlockTakes("factionfuel", mod, level)) return;
    const char *p = args;
    char name[FACTION_FUEL_SIZE + 2];
    int len = readSpellQuoted(&p, name, sizeof name);
    if (len <= 0 || len >= FACTION_FUEL_SIZE) {
        refuseFactionLine("factionfuel", mod, len <= 0 ? "no_name" : "name_too_long", "faction=%s text=%.40s", factionBlock.draft.name, args);
        return;
    }
    snprintf(factionBlock.draft.fuel, sizeof factionBlock.draft.fuel, "%.*s", (int)(sizeof factionBlock.draft.fuel) - 1, name);
    factionBlock.draft.hasFuel = 1, factionBlock.draft.lineMods[FACTION_LINE_FUEL] = mod;
}

static void factionspawnLine(const char *args, int mod, int level) {
    if (!factionBlockTakes("factionspawn", mod, level)) return;
    Faction *f = &factionBlock.draft;
    const char *p = args;
    long long min, use, chance;
    FactionSpawn spawn = {0};
    const char *reason = NULL;
    if (!readSpellNumber(&p, &min) || !readSpellNumber(&p, &use) || !readSpellNumber(&p, &chance)) reason = "bad_number";
    else if (min < 0 || min > 10000 || use < 0 || use > min || chance < 1 || chance > 100) reason = "bad_number";
    else {
        int len = readSpellQuoted(&p, spawn.group, sizeof spawn.group);
        if (len <= 0) reason = "no_group";
        else if (len >= FACTION_GROUP_SIZE) reason = "group_too_long";
    }
    if (!reason) {
        while (*p == ' ' || *p == '\t') p++;
        int terrain = *p && *p != '\r' && *p != '\n' && *p != '#' ? factionWordChoice(p, FACTION_TERRAIN_WORDS, 3) : -1;
        if (terrain >= 0) spawn.terrain = terrain + FACTION_TERRAIN_MAGMA;
        else if (*p && *p != '\r' && *p != '\n' && *p != '#') reason = "bad_terrain";
    }
    if (!reason && !growFactionList((void **)&f->spawns, &f->spawnRoom, f->hasSpawns ? f->spawnCount : 0, sizeof *f->spawns)) reason = "out_of_memory";
    if (reason) {
        refuseFactionLine("factionspawn", mod, reason, "faction=%s text=%.60s", f->name, args);
        return;
    }
    if (!f->hasSpawns) f->spawnCount = 0, f->hasSpawns = 1;
    spawn.min = (int)min, spawn.use = (int)use, spawn.chance = (int)chance, spawn.line = mod == FACTION_MOD_SCRIPT ? 0 : G32(RVA_MOD_LINE);
    spawn.mod = mod;
    f->spawns[f->spawnCount++] = spawn;
}

static int factionNameOrNone(const char *word, const char *args, int mod, char *out, size_t size) {
    static const char *const NONE[] = {"none"};
    if (factionWordChoice(args, NONE, 1) == 0) return out[0] = 0, 0;
    const char *p = args;
    char name[MONSTER_NAME_SIZE + 2];
    int len = readSpellQuoted(&p, name, sizeof name);
    if (len <= 0 || (size_t)len >= size) {
        refuseFactionLine(word, mod, len <= 0 ? "no_name" : "name_too_long", "faction=%s text=%.40s", factionBlock.draft.name, args);
        return -1;
    }
    snprintf(out, size, "%.*s", (int)(size) - 1, name);
    return 1;
}

static void factionmonumentLine(const char *args, int mod, int level) {
    if (!factionBlockTakes("factionmonument", mod, level)) return;
    if (factionNameOrNone("factionmonument", args, mod, factionBlock.draft.monument, sizeof factionBlock.draft.monument) >= 0)
        factionBlock.draft.hasMonument = 1, factionBlock.draft.lineMods[FACTION_LINE_MONUMENT] = mod;
}

static void factionmonumentruleLine(const char *args, int mod, int level) {
    int on = factionOnOffLine("factionmonumentrule", args, mod, level);
    if (on >= 0) factionBlock.draft.monumentRule = on, factionBlock.draft.hasMonumentRule = 1;
}

static int factionNewsFormatOk(const char *news) {
    int names = 0;
    for (const char *c = news; *c; c++) {
        if (*c != '%') continue;
        if (c[1] == '%') c++;
        else if (c[1] == 's' && !names++) c++;
        else return 0;
    }
    return 1;
}

static void factionplaneshiftLine(const char *args, int mod, int level) {
    if (!factionBlockTakes("factionplaneshift", mod, level)) return;
    Faction *f = &factionBlock.draft;
    static const char *const NONE[] = {"none"};
    if (factionWordChoice(args, NONE, 1) == 0) {
        f->shiftMonster[0] = 0, f->hasShift = 1;
        return;
    }
    const char *p = args;
    char name[MONSTER_NAME_SIZE + 2];
    long long percent, each;
    int len = readSpellQuoted(&p, name, sizeof name);
    const char *reason = len <= 0 ? "no_name" : len >= MONSTER_NAME_SIZE ? "name_too_long"
                       : !readSpellNumber(&p, &percent) || !readSpellNumber(&p, &each) || percent < 1 || percent > 100 || each < 1 || each > 100 ? "bad_number"
                       : NULL;
    if (reason) {
        refuseFactionLine("factionplaneshift", mod, reason, "faction=%s text=%.60s", f->name, args);
        return;
    }
    snprintf(f->shiftMonster, sizeof f->shiftMonster, "%.*s", (int)(sizeof f->shiftMonster) - 1, name);
    f->shiftPercent = (int)percent, f->shiftEach = (int)each, f->hasShift = 1, f->lineMods[FACTION_LINE_SHIFT] = mod;
}

static void factionloyaltyLine(const char *args, int mod, int level) {
    if (!factionBlockTakes("factionloyalty", mod, level)) return;
    if (factionNameOrNone("factionloyalty", args, mod, factionBlock.draft.loyaltyMonster, sizeof factionBlock.draft.loyaltyMonster) >= 0)
        factionBlock.draft.hasLoyalty = 1, factionBlock.draft.lineMods[FACTION_LINE_LOYALTY] = mod;
}

static void factiongatherLine(const char *args, int mod, int level) {
    if (!factionBlockTakes("factiongather", mod, level)) return;
    static const char *const NONE[] = {"none"};
    const char *p = args;
    long long ability;
    if (factionWordChoice(args, NONE, 1) == 0) ability = 0;
    else if (!readSpellNumber(&p, &ability) || ability < 1 || ability > 0xffff) {
        refuseFactionLine("factiongather", mod, "bad_number", "faction=%s text=%.40s", factionBlock.draft.name, args);
        return;
    }
    factionBlock.draft.gatherAbility = (int)ability, factionBlock.draft.hasGather = 1;
}

static void factiongatewayLine(const char *args, int mod, int level) {
    if (!factionBlockTakes("factiongateway", mod, level)) return;
    Faction *f = &factionBlock.draft;
    static const char *const NONE[] = {"none"};
    if (factionWordChoice(args, NONE, 1) == 0) {
        f->gatewayFuel = 0, f->hasGateway = 1;
        return;
    }
    const char *p = args;
    long long fuel, ruin, gate, exitTerrain;
    char news[FACTION_NEWS_SIZE + 2] = "";
    int newsLen = 0;
    const char *reason = NULL;
    if (!readSpellNumber(&p, &fuel) || !readSpellNumber(&p, &ruin) || !readSpellNumber(&p, &gate) || !readSpellNumber(&p, &exitTerrain)
        || fuel < 1 || fuel > 10000 || ruin < 0 || ruin >= TERRAIN_TABLE_MAX || gate < 0 || gate >= TERRAIN_TABLE_MAX || exitTerrain < 0 || exitTerrain >= TERRAIN_TABLE_MAX)
        reason = "bad_number";
    else {
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '"' && ((newsLen = readSpellQuoted(&p, news, sizeof news)) <= 0 || newsLen >= FACTION_NEWS_SIZE)) reason = "bad_news";
        else if (newsLen > 0 && (!factionNewsFormatOk(news) || strstr(news, "%s"))) reason = "bad_news";
    }
    if (reason) {
        factionTail.kind = FACTION_TAIL_REFUSED;
        refuseFactionLine("factiongateway", mod, reason, "faction=%s text=%.60s", f->name, args);
        return;
    }
    f->gatewayFuel = (int)fuel, f->gatewayRuin = (int)ruin, f->gatewayGate = (int)gate, f->gatewayExit = (int)exitTerrain, f->hasGateway = 1;
    snprintf(f->gatewayNews, sizeof f->gatewayNews, "%s", news);
    openFactionTail(FACTION_TAIL_GATEWAY, 1, args);
}

static void factionavoidLine(const char *args, int mod, int level) {
    if (!factionBlockTakes("factionavoid", mod, level)) return;
    Faction *f = &factionBlock.draft;
    static const char *const NONE[] = {"none"};
    if (factionWordChoice(args, NONE, 1) == 0) {
        f->avoidCount = 0, f->hasAvoid = 1;
        return;
    }
    const char *p = args;
    char name[FACTION_NAME_SIZE + 2];
    long long percent;
    int len = readSpellQuoted(&p, name, sizeof name);
    const char *reason = len <= 0 ? "no_name" : len >= FACTION_NAME_SIZE ? "name_too_long"
                       : !readSpellNumber(&p, &percent) || percent < 0 || percent > 100 ? "bad_number"
                       : f->hasAvoid && f->avoidCount >= FACTION_AVOID_MAX ? "too_many_avoids"
                       : NULL;
    if (reason) {
        refuseFactionLine("factionavoid", mod, reason, "faction=%s text=%.60s", f->name, args);
        return;
    }
    if (!f->hasAvoid) f->avoidCount = 0, f->hasAvoid = 1;
    snprintf(f->avoidName[f->avoidCount], sizeof f->avoidName[0], "%.*s", (int)(sizeof f->avoidName[0]) - 1, name);
    f->avoidPercent[f->avoidCount++] = (int)percent;
}

static int readFactionTerrainPlane(const char *p, int *terrain, char *plane, size_t size) {
    while (*p == ' ' || *p == '\t') p++;
    long long code = -1;
    if ((*p == '-' || (*p >= '0' && *p <= '9')) && (!readSpellNumber(&p, &code) || code < TERRAIN_MATCH_CODE_MIN || code > 1999)) return 0;
    while (*p == ' ' || *p == '\t') p++;
    plane[0] = 0;
    if (*p == '"') {
        char name[PLANE_NAME_SIZE + 2];
        int len = readSpellQuoted(&p, name, sizeof name);
        if (len <= 0 || (size_t)len >= size) return 0;
        snprintf(plane, size, "%.*s", (int)(size) - 1, name);
    }
    *terrain = (int)code;
    return 1;
}

static void factionunitsLine(const char *args, int mod, int level) {
    if (!factionBlockTakes("factionunits", mod, level)) return;
    Faction *f = &factionBlock.draft;
    FactionUnits u = {0};
    const char *p = args;
    long long count, chance;
    int len = readSpellQuoted(&p, u.monster, sizeof u.monster);
    const char *reason = len <= 0 ? "no_name" : len >= MONSTER_NAME_SIZE ? "name_too_long"
                       : !readSpellNumber(&p, &count) || count < 1 || count > FACTION_UNIT_COUNT_MAX ? "bad_count"
                       : !readSpellNumber(&p, &chance) || chance < 1 || chance > 100 ? "bad_chance"
                       : !readFactionTerrainPlane(p, &u.terrain, u.plane, sizeof u.plane) ? "bad_value"
                       : !growFactionList((void **)&f->units, &f->unitRoom, f->unitCount, sizeof *f->units) ? "out_of_memory"
                       : NULL;
    if (reason) {
        factionTail.kind = FACTION_TAIL_REFUSED;
        refuseFactionLine("factionunits", mod, reason, "faction=%s text=%.60s", f->name, args);
        return;
    }
    u.count = (int)count, u.chance = (int)chance, u.line = factionPlaneLine(u.plane, mod, &u.file), u.mod = mod;
    f->units[f->unitCount++] = u;
    openFactionTail(FACTION_TAIL_UNITS, 1, args);
}

static void factionpopulateterrainLine(const char *args, int mod, int level) {
    if (!factionBlockTakes("factionpopulateterrain", mod, level)) return;
    Faction *f = &factionBlock.draft;
    FactionTake t = {0};
    const char *p = args;
    while (*p == ' ' || *p == '\t') p++;
    const char *reason = *p != '-' && (*p < '0' || *p > '9') ? "bad_terrain"
                       : !readFactionTerrainPlane(p, &t.terrain, t.plane, sizeof t.plane) || t.terrain == -1 ? "bad_terrain"
                       : f->takeCount >= FACTION_TAKES_MAX ? "too_many_terrains"
                       : NULL;
    if (reason) {
        factionTail.kind = FACTION_TAIL_REFUSED;
        refuseFactionLine("factionpopulateterrain", mod, reason, "faction=%s text=%.60s", f->name, args);
        return;
    }
    t.line = factionPlaneLine(t.plane, mod, &t.file), t.mod = mod;
    f->takes[f->takeCount++] = t;
    openFactionTail(FACTION_TAIL_TAKE, 1, args);
}

static void factionhorrorsLine(const char *args, int mod, int level) {
    int on = factionOnOffLine("factionhorrors", args, mod, level);
    if (on >= 0) factionBlock.draft.horrors = on, factionBlock.draft.hasHorrors = 1;
}

static void setFactionTailEvent(const char *plane, int planeOwnLine, int mod) {
    Faction *f = &factionBlock.draft;
    int caravan = factionTail.kind == FACTION_TAIL_CARAVAN, at = caravan ? FACTION_LINE_CARAVAN : FACTION_LINE_EVENT;
    char *to = caravan ? f->caravanPlane : f->eventPlane;
    snprintf(to, PLANE_NAME_SIZE, "%.*s", PLANE_NAME_SIZE - 1, plane);
    int line = factionPlaneLine(to, mod, &f->lineFiles[at]);
    f->lineMods[at] = mod, f->planeOwnLines[at] = planeOwnLine;
    if (caravan) {
        f->caravanTurn = factionTail.turn, f->caravanChance = factionTail.chance, f->caravanTerrain = factionTail.terrain, f->hasCaravan = 1;
        f->caravanPlaneLine = line;
        snprintf(f->caravanGroup, sizeof f->caravanGroup, "%.*s", (int)(sizeof f->caravanGroup) - 1, factionTail.name);
        snprintf(f->caravanNews, sizeof f->caravanNews, "%.*s", (int)(sizeof f->caravanNews) - 1, factionTail.news);
    } else {
        f->eventTurn = factionTail.turn, f->eventChance = factionTail.chance, f->eventTerrain = factionTail.terrain, f->hasEvent = 1;
        f->eventPlaneLine = line;
        snprintf(f->eventUnfinished, sizeof f->eventUnfinished, "%.*s", (int)(sizeof f->eventUnfinished) - 1, factionTail.name);
        snprintf(f->eventNews, sizeof f->eventNews, "%.*s", (int)(sizeof f->eventNews) - 1, factionTail.news);
    }
    factionTail.set = 1;
}

static const char *readFactionEvent(int kind, const char *args, int chanceMax, char *plane, size_t planeSize) {
    const char *p = args;
    long long turn, chance, terrain;
    char name[FACTION_GROUP_SIZE + 2] = "", news[FACTION_NEWS_SIZE + 2] = "";
    int caravan = kind == FACTION_TAIL_CARAVAN, len;
    plane[0] = 0;
    if (!readSpellNumber(&p, &turn) || !readSpellNumber(&p, &chance) || turn < 0 || turn > 100000 || chance < 1 || chance > chanceMax) return "bad_number";
    skipSpaces(&p);
    int oldForm = *p != '-' && (*p < '0' || *p > '9');
    if (oldForm && ((len = readSpellQuoted(&p, plane, planeSize)) <= 0 || len >= PLANE_NAME_SIZE)) return "bad_plane";
    if (!readSpellNumber(&p, &terrain) || terrain < TERRAIN_MATCH_CODE_MIN || terrain > 1999) return "bad_terrain";
    skipSpaces(&p);
    if (caravan) {
        if (*p == '"' && ((len = readSpellQuoted(&p, name, sizeof name)) < 0 || len >= FACTION_GROUP_SIZE)) return "bad_group";
    } else if ((len = readSpellQuoted(&p, name, MONSTER_NAME_SIZE + 2)) <= 0 || len >= MONSTER_NAME_SIZE) return "bad_monster";
    skipSpaces(&p);
    if (*p == '"' && !oldForm) return "use_factionnews";
    if (*p == '"' && ((len = readSpellQuoted(&p, news, sizeof news)) <= 0 || len >= FACTION_NEWS_SIZE || !factionNewsFormatOk(news))) return "bad_news";
    if (!oldForm && !isLineEnd(p)) return "bad_value";
    openFactionTail(kind, 0, args);
    factionTail.turn = (int)turn, factionTail.chance = (int)chance, factionTail.terrain = (int)terrain;
    memcpy(factionTail.name, name, sizeof factionTail.name);
    memcpy(factionTail.news, news, sizeof factionTail.news);
    return NULL;
}

static void closeFactionTail(void) {
    if (!factionTail.set && (factionTail.kind == FACTION_TAIL_EVENT || factionTail.kind == FACTION_TAIL_CARAVAN))
        refuseC5mLine(factionTail.kind == FACTION_TAIL_EVENT ? "factionmonumentevent" : "factioncaravan", spellModName(factionBlock.mod), "no_factionplane",
                      "line=%d faction=%s text=%.60s", factionTail.line, factionBlock.draft.name, factionTail.text);
    factionTail.kind = FACTION_TAIL_NONE;
}

static void factionplaneLine(const char *args, int mod, int level) {
    if (!factionBlockTakes("factionplane", mod, level)) return;
    if (factionTail.kind == FACTION_TAIL_REFUSED) return;
    Faction *f = &factionBlock.draft;
    const char *p = args;
    char plane[PLANE_NAME_SIZE + 2] = "";
    int kind = factionTail.kind, len = readSpellQuoted(&p, plane, sizeof plane);
    const char *reason = kind == FACTION_TAIL_NONE || kind == FACTION_TAIL_GATEWAY ? "line_takes_no_plane"
                       : len <= 0                                                  ? "no_name"
                       : len >= PLANE_NAME_SIZE                                    ? "name_too_long"
                       : !isLineEnd(p)                                             ? "bad_value"
                       : NULL;
    if (reason) {
        refuseFactionLine("factionplane", mod, reason, "faction=%s text=%.60s", f->name, args);
        if (kind == FACTION_TAIL_UNITS) f->unitCount--;
        else if (kind == FACTION_TAIL_TAKE) f->takeCount--;
        else if (kind == FACTION_TAIL_SITE) {
            const FactionSite *b = &factionTail.before;
            f->hasSpawnSite = b->hasSite, f->spawnSite = b->site, f->spawnPlaneLine = b->planeLine;
            f->lineMods[FACTION_LINE_SPAWN_SITE] = b->mod, f->planeOwnLines[FACTION_LINE_SPAWN_SITE] = b->planeOwnLine;
            f->lineFiles[FACTION_LINE_SPAWN_SITE] = b->file;
            memcpy(f->spawnPlane, b->plane, sizeof f->spawnPlane);
        }
        if (kind != FACTION_TAIL_NONE && kind != FACTION_TAIL_GATEWAY) factionTail.kind = FACTION_TAIL_REFUSED;
        return;
    }
    if (kind == FACTION_TAIL_UNITS) {
        FactionUnits *u = &f->units[f->unitCount - 1];
        snprintf(u->plane, sizeof u->plane, "%.*s", (int)(sizeof u->plane) - 1, plane);
        u->line = factionPlaneLine(u->plane, mod, &u->file), u->planeOwnLine = 1;
    } else if (kind == FACTION_TAIL_TAKE) {
        FactionTake *t = &f->takes[f->takeCount - 1];
        snprintf(t->plane, sizeof t->plane, "%.*s", (int)(sizeof t->plane) - 1, plane);
        t->line = factionPlaneLine(t->plane, mod, &t->file), t->planeOwnLine = 1;
    } else if (kind == FACTION_TAIL_SITE) {
        snprintf(f->spawnPlane, sizeof f->spawnPlane, "%.*s", (int)(sizeof f->spawnPlane) - 1, plane);
        f->spawnPlaneLine = factionPlaneLine(f->spawnPlane, mod, &f->lineFiles[FACTION_LINE_SPAWN_SITE]);
        f->planeOwnLines[FACTION_LINE_SPAWN_SITE] = 1;
    } else setFactionTailEvent(plane, 1, mod);
}

static void factionnewsLine(const char *args, int mod, int level) {
    if (!factionBlockTakes("factionnews", mod, level)) return;
    if (factionTail.kind == FACTION_TAIL_REFUSED) return;
    Faction *f = &factionBlock.draft;
    const char *p = args;
    char news[FACTION_NEWS_SIZE + 2] = "";
    int kind = factionTail.kind, len = readSpellQuoted(&p, news, sizeof news);
    const char *reason = kind != FACTION_TAIL_GATEWAY && kind != FACTION_TAIL_EVENT && kind != FACTION_TAIL_CARAVAN ? "line_takes_no_news"
                       : len <= 0 || len >= FACTION_NEWS_SIZE || !factionNewsFormatOk(news)                         ? "bad_news"
                       : kind == FACTION_TAIL_GATEWAY && strstr(news, "%s")                                         ? "bad_news"
                       : !isLineEnd(p)                                                                              ? "bad_value"
                       : NULL;
    if (reason) {
        refuseFactionLine("factionnews", mod, reason, "faction=%s text=%.60s", f->name, args);
        return;
    }
    memcpy(factionTail.news, news, sizeof factionTail.news);
    if (kind == FACTION_TAIL_GATEWAY) snprintf(f->gatewayNews, sizeof f->gatewayNews, "%.*s", (int)(sizeof f->gatewayNews) - 1, news);
    else if (factionTail.set && kind == FACTION_TAIL_EVENT) snprintf(f->eventNews, sizeof f->eventNews, "%.*s", (int)(sizeof f->eventNews) - 1, news);
    else if (factionTail.set) snprintf(f->caravanNews, sizeof f->caravanNews, "%.*s", (int)(sizeof f->caravanNews) - 1, news);
}

static void factioncaravanLine(const char *args, int mod, int level) {
    if (!factionBlockTakes("factioncaravan", mod, level)) return;
    Faction *f = &factionBlock.draft;
    static const char *const NONE[] = {"none"};
    if (factionWordChoice(args, NONE, 1) == 0) {
        f->caravanTurn = -1, f->hasCaravan = 1;
        return;
    }
    char plane[PLANE_NAME_SIZE + 2];
    const char *reason = readFactionEvent(FACTION_TAIL_CARAVAN, args, 350, plane, sizeof plane);
    if (reason) {
        factionTail.kind = FACTION_TAIL_REFUSED;
        refuseFactionLine("factioncaravan", mod, reason, "faction=%s text=%.60s", f->name, args);
        return;
    }
    if (plane[0]) setFactionTailEvent(plane, 0, mod);
}

static void factionmonumenteventLine(const char *args, int mod, int level) {
    if (!factionBlockTakes("factionmonumentevent", mod, level)) return;
    Faction *f = &factionBlock.draft;
    static const char *const NONE[] = {"none"};
    if (factionWordChoice(args, NONE, 1) == 0) {
        f->eventTurn = -1, f->hasEvent = 1;
        return;
    }
    char plane[PLANE_NAME_SIZE + 2];
    const char *reason = readFactionEvent(FACTION_TAIL_EVENT, args, 1000, plane, sizeof plane);
    if (reason) {
        factionTail.kind = FACTION_TAIL_REFUSED;
        refuseFactionLine("factionmonumentevent", mod, reason, "faction=%s text=%.60s", f->name, args);
        return;
    }
    if (plane[0]) setFactionTailEvent(plane, 0, mod);
}

// ---- coe5.addFaction -----------------------------------------------------------------------------

typedef struct {
    const char *key;
    int place;
    char kind;
} AddFactionPart;

enum { ADD_FACTION_TEXT, ADD_FACTION_WORD, ADD_FACTION_ON_OFF, ADD_FACTION_COLOUR, ADD_FACTION_ACTIVE, ADD_FACTION_SITE, ADD_FACTION_NAME_OR_NONE,
       ADD_FACTION_GATHER, ADD_FACTION_PARTS, ADD_FACTION_LIST };

static const AddFactionPart ADD_FACTION_SPAWN[] = {{"min", 0, 'n'}, {"use", 0, 'n'}, {"chance", 0, 'n'}, {"group", 0, 'q'}, {"terrain", 0, 'W'}};
static const AddFactionPart ADD_FACTION_EVENT[] = {{"turn", 0, 'n'}, {"chance", 0, 'n'}, {"plane", 0, 'q'}, {"terrain", 0, 'n'},
                                                   {"unfinished", 0, 'q'}, {"news", 0, 'Q'}};
static const AddFactionPart ADD_FACTION_SHIFT[] = {{"monster", 0, 'q'}, {"percent", 0, 'n'}, {"each", 0, 'n'}};
static const AddFactionPart ADD_FACTION_GATEWAY[] = {{"fuel", 0, 'n'}, {"ruin", 0, 'n'}, {"gate", 0, 'n'}, {"exit", 0, 'n'}, {"news", 0, 'Q'}};
static const AddFactionPart ADD_FACTION_CARAVAN[] = {{"turn", 0, 'n'}, {"chance", 0, 'n'}, {"plane", 0, 'q'}, {"terrain", 0, 'n'},
                                                     {"group", 0, 'g'}, {"news", 0, 'Q'}};
static const AddFactionPart ADD_FACTION_AVOID[] = {{"name", 0, 'q'}, {"percent", 0, 'n'}};
static const AddFactionPart ADD_FACTION_UNITS[] = {{"monster", 0, 'q'}, {"count", 0, 'n'}, {"chance", 0, 'n'}, {"terrain", 0, 'N'}, {"plane", 0, 'Q'}};
static const AddFactionPart ADD_FACTION_TAKE[] = {{"terrain", 0, 'n'}, {"plane", 0, 'Q'}};

#define ADD_FACTION_PARTS_OF(table) table, (int)(sizeof table / sizeof table[0])

static const struct {
    const char *field;
    void (*line)(const char *args, int mod, int level);
    int kind;
    const AddFactionPart *parts;
    int partCount;
} ADD_FACTION_FIELDS[] = {
    {"like", factionlikeLine, ADD_FACTION_TEXT, NULL, 0},
    {"color", NULL, ADD_FACTION_COLOUR, NULL, 0},
    {"home", factionhomeLine, ADD_FACTION_TEXT, NULL, 0},
    {"active", factionactiveLine, ADD_FACTION_ACTIVE, NULL, 0},
    {"populate", factionpopulateLine, ADD_FACTION_ON_OFF, NULL, 0},
    {"wander", factionwanderLine, ADD_FACTION_TEXT, NULL, 0},
    {"wanderGate", factionwandergateLine, ADD_FACTION_ON_OFF, NULL, 0},
    {"tithe", factiontitheLine, ADD_FACTION_ON_OFF, NULL, 0},
    {"worldEvents", factionworldeventsLine, ADD_FACTION_ON_OFF, NULL, 0},
    {"conquest", factionconquestLine, ADD_FACTION_WORD, NULL, 0},
    {"statue", factionstatueLine, ADD_FACTION_ON_OFF, NULL, 0},
    {"spawnSite", factionspawnsiteLine, ADD_FACTION_SITE, NULL, 0},
    {"spawnPlane", NULL, ADD_FACTION_SITE, NULL, 0},
    {"fuel", factionfuelLine, ADD_FACTION_TEXT, NULL, 0},
    {"spawns", factionspawnLine, ADD_FACTION_LIST, ADD_FACTION_PARTS_OF(ADD_FACTION_SPAWN)},
    {"monument", factionmonumentLine, ADD_FACTION_NAME_OR_NONE, NULL, 0},
    {"monumentRule", factionmonumentruleLine, ADD_FACTION_ON_OFF, NULL, 0},
    {"monumentEvent", factionmonumenteventLine, ADD_FACTION_PARTS, ADD_FACTION_PARTS_OF(ADD_FACTION_EVENT)},
    {"planeShift", factionplaneshiftLine, ADD_FACTION_PARTS, ADD_FACTION_PARTS_OF(ADD_FACTION_SHIFT)},
    {"loyalty", factionloyaltyLine, ADD_FACTION_NAME_OR_NONE, NULL, 0},
    {"gather", factiongatherLine, ADD_FACTION_GATHER, NULL, 0},
    {"gateway", factiongatewayLine, ADD_FACTION_PARTS, ADD_FACTION_PARTS_OF(ADD_FACTION_GATEWAY)},
    {"caravan", factioncaravanLine, ADD_FACTION_PARTS, ADD_FACTION_PARTS_OF(ADD_FACTION_CARAVAN)},
    {"horrors", factionhorrorsLine, ADD_FACTION_ON_OFF, NULL, 0},
    {"avoid", factionavoidLine, ADD_FACTION_LIST, ADD_FACTION_PARTS_OF(ADD_FACTION_AVOID)},
    {"units", factionunitsLine, ADD_FACTION_LIST, ADD_FACTION_PARTS_OF(ADD_FACTION_UNITS)},
    {"populateTerrain", factionpopulateterrainLine, ADD_FACTION_LIST, ADD_FACTION_PARTS_OF(ADD_FACTION_TAKE)},
};

#define ADD_FACTION_LINE_SIZE 1024

static const char *addFactionValue(lua_State *L, int index, char kind, char *out, size_t size) {
    size_t used = strlen(out);
    int n;
    if (kind == 'n' || kind == 'N') {
        int whole = 0;
        lua_Integer value = lua_type(L, index) == LUA_TNUMBER ? lua_tointegerx(L, index, &whole) : 0;
        if (!whole) return "bad_number";
        n = snprintf(out + used, size - used, " %lld", (long long)value);
    } else {
        size_t length;
        const char *text = lua_type(L, index) == LUA_TSTRING ? lua_tolstring(L, index, &length) : NULL;
        if (!text || strlen(text) != length || strpbrk(text, "\"\r\n")) return "bad_text";
        n = snprintf(out + used, size - used, kind == 'w' || kind == 'W' ? " %s" : " \"%s\"", text);
    }
    return n < 0 || (size_t)n >= size - used ? "too_long" : NULL;
}

static const char *addFactionParts(lua_State *L, int index, const AddFactionPart *parts, int count, char *out, size_t size) {
    if (lua_type(L, index) != LUA_TTABLE) return "bad_field";
    const char *reason = NULL;
    int top = lua_gettop(L);
    for (int i = 0; i < count && !reason; i++) {
        if (parts[i].key) lua_getfield(L, index, parts[i].key);
        else lua_rawgeti(L, index, parts[i].place);
        if (!lua_isnil(L, -1)) reason = addFactionValue(L, -1, parts[i].kind, out, size);
        else if (parts[i].kind == 'g') {
            lua_pushliteral(L, "");
            reason = addFactionValue(L, -1, 'q', out, size);
        } else if (parts[i].kind != 'Q' && parts[i].kind != 'W' && parts[i].kind != 'N') reason = "missing_value";
        lua_settop(L, top);
    }
    return reason;
}

static const char *feedAddFactionField(lua_State *L, int index, int field) {
    char line[ADD_FACTION_LINE_SIZE] = "";
    int kind = ADD_FACTION_FIELDS[field].kind, type = lua_type(L, index);
    void (*handler)(const char *, int, int) = ADD_FACTION_FIELDS[field].line;
    const char *reason = NULL;
    switch (kind) {
    case ADD_FACTION_TEXT:
    case ADD_FACTION_WORD: reason = addFactionValue(L, index, kind == ADD_FACTION_TEXT ? 'q' : 'w', line, sizeof line); break;
    case ADD_FACTION_ON_OFF:
        if (type != LUA_TBOOLEAN) return "bad_field";
        snprintf(line, sizeof line, " %s", lua_toboolean(L, index) ? "on" : "off");
        break;
    case ADD_FACTION_COLOUR: {
        float colour[3];
        for (int i = 0; i < 3; i++) {
            int number = 0;
            if (type == LUA_TTABLE) lua_rawgeti(L, index, i + 1), number = lua_type(L, -1) == LUA_TNUMBER;
            lua_Number value = number ? lua_tonumber(L, -1) : -1;
            if (type == LUA_TTABLE) lua_pop(L, 1);
            if (!(value >= 0 && value <= 1)) return "bad_color";
            colour[i] = (float)value;
        }
        if (type == LUA_TTABLE && lua_rawlen(L, index) != 3) return "bad_color";
        memcpy(factionBlock.draft.colour, colour, sizeof colour);
        factionBlock.draft.hasColour = 1;
        return NULL;
    }
    case ADD_FACTION_ACTIVE:
        if (type == LUA_TNUMBER) {
            snprintf(line, sizeof line, " portals");
            reason = addFactionValue(L, index, 'n', line, sizeof line);
        } else reason = addFactionValue(L, index, 'w', line, sizeof line);
        break;
    case ADD_FACTION_SITE:
        if (!handler) {
            lua_getfield(L, 1, "spawnSite");
            int site = !lua_isnil(L, -1);
            lua_pop(L, 1);
            return site ? NULL : "bad_field";
        }
        reason = addFactionValue(L, index, 'w', line, sizeof line);
        lua_getfield(L, 1, "spawnPlane");
        if (!reason && !lua_isnil(L, -1)) reason = addFactionValue(L, lua_gettop(L), 'q', line, sizeof line);
        lua_pop(L, 1);
        break;
    case ADD_FACTION_NAME_OR_NONE:
    case ADD_FACTION_GATHER:
        if (type == LUA_TBOOLEAN && !lua_toboolean(L, index)) snprintf(line, sizeof line, " none");
        else reason = addFactionValue(L, index, kind == ADD_FACTION_GATHER ? 'n' : 'q', line, sizeof line);
        break;
    case ADD_FACTION_PARTS:
        if (type == LUA_TBOOLEAN && !lua_toboolean(L, index)) snprintf(line, sizeof line, " none");
        else reason = addFactionParts(L, index, ADD_FACTION_FIELDS[field].parts, ADD_FACTION_FIELDS[field].partCount, line, sizeof line);
        break;
    case ADD_FACTION_LIST: {
        size_t count = type == LUA_TTABLE ? lua_rawlen(L, index) : 0;
        if (type != LUA_TTABLE && !(type == LUA_TBOOLEAN && !lua_toboolean(L, index))) return "bad_field";
        if (!count) {
            if (handler == factionspawnLine) factionBlock.draft.spawnCount = 0, factionBlock.draft.hasSpawns = 1;
            else if (handler == factionavoidLine) handler(" none", FACTION_MOD_SCRIPT, 2);
            return NULL;
        }
        for (size_t i = 1; i <= count && !factionBlock.refused; i++) {
            line[0] = '\0';
            lua_rawgeti(L, index, (lua_Integer)i);
            reason = addFactionParts(L, lua_gettop(L), ADD_FACTION_FIELDS[field].parts, ADD_FACTION_FIELDS[field].partCount, line, sizeof line);
            lua_pop(L, 1);
            if (reason) return reason;
            handler(line, FACTION_MOD_SCRIPT, 2);
        }
        return NULL;
    }
    }
    if (reason) return reason;
    handler(line, FACTION_MOD_SCRIPT, 2);
    return NULL;
}

static int addFactionKeysKnown(lua_State *L, char *bad, size_t size) {
    lua_pushnil(L);
    while (lua_next(L, 1)) {
        lua_pop(L, 1);
        int known = 0;
        if (lua_type(L, -1) == LUA_TSTRING) {
            const char *key = lua_tostring(L, -1);
            known = !strcmp(key, "name");
            for (size_t i = 0; !known && i < sizeof ADD_FACTION_FIELDS / sizeof ADD_FACTION_FIELDS[0]; i++) known = !strcmp(key, ADD_FACTION_FIELDS[i].field);
        }
        if (!known) {
            snprintf(bad, size, "%.40s", lua_type(L, -1) == LUA_TSTRING ? lua_tostring(L, -1) : "(not a name)");
            lua_pop(L, 1);
            return 0;
        }
    }
    return 1;
}

static void settleFactionMonsterNames(Faction *f);
static void refuseUnknownSpawns(const Faction *f);

static int lAddFaction(lua_State *L) {
    luaL_checktype(L, 1, LUA_TTABLE);
    lua_settop(L, 1);
    const char *mod = runningLuaMod();
    lua_getfield(L, 1, "name");
    const char *name = lua_type(L, 2) == LUA_TSTRING ? lua_tostring(L, 2) : NULL;
    char bad[48] = "name";
    const char *reason = !luaScriptsLoading ? "not_at_load"
                       : !name || !name[0] ? "no_name"
                       : strlen(name) >= FACTION_NAME_SIZE ? "name_too_long"
                       : !addFactionKeysKnown(L, bad, sizeof bad) ? "unknown_field"
                       : NULL;
    if (reason) {
        refuseLuaCall(mod, "coe5.addFaction", reason, "field=%s name=%.40s", bad, name ? name : "-");
        lua_pushboolean(L, 0);
        return 1;
    }
    finishFactionBlock();
    freeFactionLists(&factionBlock.draft);
    memset(&factionBlock, 0, sizeof factionBlock);
    factionTail.kind = FACTION_TAIL_NONE;
    factionBlock.open = 1, factionBlock.mod = FACTION_MOD_SCRIPT, factionBlock.draft.like = FACTION_LIKE_DEFAULT;
    snprintf(factionBlock.draft.name, sizeof factionBlock.draft.name, "%s", name);
    addFactionMod = mod ? mod : "?";
    for (int i = 0; i < (int)(sizeof ADD_FACTION_FIELDS / sizeof ADD_FACTION_FIELDS[0]) && !factionBlock.refused; i++) {
        addFactionFieldNow = ADD_FACTION_FIELDS[i].field;
        lua_getfield(L, 1, addFactionFieldNow);
        const char *fieldReason = lua_isnil(L, 3) ? NULL : feedAddFactionField(L, 3, i);
        lua_settop(L, 2);
        if (fieldReason) {
            factionBlock.refused = 1;
            refuseLuaCall(addFactionMod, "coe5.addFaction", fieldReason, "field=%s faction=%s", addFactionFieldNow, name);
        }
    }
    if (!factionBlock.refused && factionPopulatesGamePlane(&factionBlock.draft)) {
        factionBlock.refused = 1;
        refuseLuaCall(addFactionMod, "coe5.addFaction", "game_plane", "field=populate faction=%s", name);
    }
    const Faction *d = &factionBlock.draft;
    for (int i = 0; !factionBlock.refused && d->hasSpawns && i < d->spawnCount; i++) {
        const char *dead = factionSpawnSiteDead(d, &d->spawns[i]);
        if (factionSpawnTerrainDead(d, &d->spawns[i])) {
            factionBlock.refused = 1;
            refuseLuaCall(addFactionMod, "coe5.addFaction", "terrain_needs_owncitadel", "field=spawns faction=%s spawn=%d terrain=%s site=%s", name, i + 1,
                          FACTION_TERRAIN_WORDS[d->spawns[i].terrain - FACTION_TERRAIN_MAGMA], FACTION_SITE_WORDS[factionDraftSpawnSite(d)]);
        } else if (dead) {
            factionBlock.refused = 1;
            refuseLuaCall(addFactionMod, "coe5.addFaction", dead, "field=spawns faction=%s spawn=%d site=%s", name, i + 1, FACTION_SITE_WORDS[factionDraftSpawnSite(d)]);
        }
    }
    int refused = factionBlock.refused;
    factionBlock.open = 0, addFactionMod = NULL;
    if (!refused) {
        reason = declareFaction(mod ? mod : "?", 0, &factionBlock.draft);
        if (reason) refuseLuaCall(mod, "coe5.addFaction", reason, "field=name name=%.40s", name);
        else {
            Faction *added = findFaction(name);
            lua_Debug caller;
            added->fromPass = FACTION_FROM_SCRIPT;
            memcpy(added->scriptColour, added->colour, sizeof added->scriptColour);
            added->scriptHasColour = added->hasColour;
            added->scriptLine = lua_getstack(L, 1, &caller) && lua_getinfo(L, "l", &caller) ? caller.currentline : 0;
            settleFactionMonsterNames(added);
            refuseUnknownSpawns(added);
        }
    }
    lua_pushboolean(L, !refused && !reason);
    return 1;
}

// ---- The line hook and the passes -----------------------------------------------------------------
static const char *factionWordLineHook(const char *line, size_t len, int mod, int level) {
    if (level != 2 || !factionBlock.open) return line;
    if (factionBlock.mod != mod || factionBlock.fileId != modFileNow()) {
        finishFactionBlock();
        return line;
    }
    if (isEndLine(line, len)) {
        finishFactionBlock();
        return NULL;
    }
    if (!isFactionBlockWord(line, len)) finishFactionBlock();
    else if (!spellWordIs(line, len, "factionplane") && !spellWordIs(line, len, "factionnews")) closeFactionTail();
    return line;
}

static void placeSavedFactions(void);
static void factionWordsBeforePass(int level) {
    if (level != 2) return;
    finishFactionBlock();
    for (int i = 0; i < factionCount; i++)
        if (factions[i].fromPass != FACTION_FROM_SCRIPT) factions[i].fromPass = FACTION_EARLIER_PASS;
        else {
            memcpy(factions[i].colour, factions[i].scriptColour, sizeof factions[i].colour);
            factions[i].hasColour = factions[i].scriptHasColour;
        }
    placeSavedFactions();
}

static const char *factionLineMod(const Faction *f, int mod) { return mod == FACTION_MOD_SCRIPT ? f->mod : spellModName(mod); }

static void settleFactionMonsterName(const Faction *f, const char *word, int line, char *name, size_t size) {
    if (!name[0]) return;
    int monster = monsterByName(name);
    if (monster < 0) refuseC5mLine(word, factionLineMod(f, f->lineMods[line]), "unknown_monster", "faction=%s monster=%s", f->name, name);
    else snprintf(name, size, "%.*s", (int)size - 1, (const char *)monsterRecord(monster));
}

static void settleFactionMonsterNames(Faction *f) {
    if (f->hasFuel) settleFactionMonsterName(f, "factionfuel", FACTION_LINE_FUEL, f->fuel, sizeof f->fuel);
    if (f->hasMonument) settleFactionMonsterName(f, "factionmonument", FACTION_LINE_MONUMENT, f->monument, sizeof f->monument);
    if (f->hasShift) settleFactionMonsterName(f, "factionplaneshift", FACTION_LINE_SHIFT, f->shiftMonster, sizeof f->shiftMonster);
    if (f->hasLoyalty) settleFactionMonsterName(f, "factionloyalty", FACTION_LINE_LOYALTY, f->loyaltyMonster, sizeof f->loyaltyMonster);
    if (f->hasCaravan && f->caravanTurn >= 0 && f->caravanGroup[0])
        refuseUnknownSummons("factioncaravan", factionLineMod(f, f->lineMods[FACTION_LINE_CARAVAN]), "faction", f->name, f->caravanGroup);
    if (f->hasEvent && f->eventTurn >= 0)
        refuseUnknownSummons("factionmonumentevent", factionLineMod(f, f->lineMods[FACTION_LINE_EVENT]), "faction", f->name, f->eventUnfinished);
}

static void refuseUnknownSpawns(const Faction *f) {
    for (int i = 0; f->hasSpawns && i < f->spawnCount; i++)
        refuseUnknownSummons("factionspawn", factionLineMod(f, f->spawns[i].mod), "faction", f->name, f->spawns[i].group);
}

static void noteFactionPlaneNames(void);

static void factionWordsAfterPass(int level) {
    if (level != 2) return;
    finishFactionBlock();
    int kept = 0;
    for (int i = 0; i < factionCount; i++) {
        if (factions[i].fromPass == FACTION_EARLIER_PASS) {
            writeLog("faction_dropped", "mod=%s name=%s reason=not_declared_this_pass", factions[i].mod, factions[i].name);
            freeFactionLists(&factions[i]);
            continue;
        }
        if (kept != i) factions[kept] = factions[i];
        settleFactionMonsterNames(&factions[kept]);
        refuseUnknownSpawns(&factions[kept]);
        kept++;
    }
    factionCount = kept;
    noteFactionPlaneNames();
}

// ---- Plane names in the faction words ------------------------------------------------------------
static const char *factionPlaneWord(int ownLine, const char *word) { return ownLine ? "factionplane" : word; }

typedef void (*FactionPlaneNameFn)(const Faction *f, const char *word, const char *field, const char *plane, int line, int mod, const char *file);
static void eachFactionPlaneName(const Faction *f, FactionPlaneNameFn fn) {
    if (f->hasHome) fn(f, "factionhome", "home", f->home, f->homeLine, f->lineMods[FACTION_LINE_HOME], f->lineFiles[FACTION_LINE_HOME]);
    if (f->hasSpawnSite && f->spawnSite == FACTION_SITE_MONUMENT)
        fn(f, factionPlaneWord(f->planeOwnLines[FACTION_LINE_SPAWN_SITE], "factionspawnsite"), "spawnPlane", f->spawnPlane, f->spawnPlaneLine, f->lineMods[FACTION_LINE_SPAWN_SITE], f->lineFiles[FACTION_LINE_SPAWN_SITE]);
    if (f->hasEvent && f->eventTurn >= 0)
        fn(f, factionPlaneWord(f->planeOwnLines[FACTION_LINE_EVENT], "factionmonumentevent"), "monumentEvent", f->eventPlane, f->eventPlaneLine, f->lineMods[FACTION_LINE_EVENT], f->lineFiles[FACTION_LINE_EVENT]);
    if (f->hasCaravan && f->caravanTurn >= 0)
        fn(f, factionPlaneWord(f->planeOwnLines[FACTION_LINE_CARAVAN], "factioncaravan"), "caravan", f->caravanPlane, f->caravanPlaneLine, f->lineMods[FACTION_LINE_CARAVAN], f->lineFiles[FACTION_LINE_CARAVAN]);
    for (int i = 0; i < f->unitCount; i++) fn(f, factionPlaneWord(f->units[i].planeOwnLine, "factionunits"), "units", f->units[i].plane, f->units[i].line, f->units[i].mod, f->units[i].file);
    for (int i = 0; i < f->takeCount; i++) fn(f, factionPlaneWord(f->takes[i].planeOwnLine, "factionpopulateterrain"), "populateTerrain", f->takes[i].plane, f->takes[i].line, f->takes[i].mod, f->takes[i].file);
}

static void refuseUnknownFactionPlane(const Faction *f, const char *word, const char *field, const char *plane, int line, int mod, const char *file) {
    (void)file;
    if (!plane[0] || !isPlaneNameMissing(plane)) return;
    if (f->fromPass == FACTION_FROM_SCRIPT)
        refuseLuaCall(f->mod, "coe5.addFaction", "unknown_plane", "field=%s faction=%s plane=%s line=%d", field, f->name, plane, f->scriptLine);
    else refuseC5mLine(word, factionLineMod(f, mod), "unknown_plane", "line=%d faction=%s plane=%s", line, f->name, plane);
}

static void refuseUnknownFactionPlanes(void) {
    for (int i = 0; i < factionCount; i++)
        if (factions[i].fromPass != FACTION_EARLIER_PASS) eachFactionPlaneName(&factions[i], refuseUnknownFactionPlane);
}

static void refuseFactionPlanesAfterScripts(int level) {
    if (level != 2 || !startupFinished) return;
    refuseUnknownFactionPlanes();
}

static void noteFactionPlaneName(const Faction *f, const char *word, const char *field, const char *plane, int line, int mod, const char *file) {
    (void)word, (void)field;
    if (plane[0]) notePlaneNameAt(plane, factionLineMod(f, mod), file ? file : "", line, 0);
}

static void noteFactionPlaneNames(void) {
    for (int i = 0; i < factionCount; i++)
        if (factions[i].fromPass != FACTION_FROM_SCRIPT) eachFactionPlaneName(&factions[i], noteFactionPlaneName);
}

static void noteScriptFactionPlaneName(const Faction *f, const char *word, const char *field, const char *plane, int line, int mod, const char *at) {
    (void)word, (void)field, (void)line, (void)mod, (void)at;
    char file[MAX_PATH];
    scriptPathOfMod(f->mod, file, sizeof file);
    if (plane[0]) notePlaneNameAt(plane, f->mod, file, f->scriptLine, 1);
}

static void noteScriptFactionPlaneNames(void) {
    for (int i = 0; i < factionCount; i++)
        if (factions[i].fromPass == FACTION_FROM_SCRIPT) eachFactionPlaneName(&factions[i], noteScriptFactionPlaneName);
}

static void factionWordsInit(void) {
    int words = apiAddModCommand("newfaction", newfactionLine) + apiAddModCommand("selectfaction", selectfactionLine) +
                apiAddModCommand("clearfaction", clearfactionLine) + apiAddModCommand("factionname", factionnameLine) +
                apiAddModCommand("factionlike", factionlikeLine) +
                apiAddModCommand("factioncolor", factioncolorLine) + apiAddModCommand("factionhome", factionhomeLine) +
                apiAddModCommand("factionactive", factionactiveLine) + apiAddModCommand("factionpopulate", factionpopulateLine) +
                apiAddModCommand("factionwander", factionwanderLine) + apiAddModCommand("factionwandergate", factionwandergateLine) +
                apiAddModCommand("factiontithe", factiontitheLine) + apiAddModCommand("factionworldevents", factionworldeventsLine) +
                apiAddModCommand("factionconquest", factionconquestLine) + apiAddModCommand("factionstatue", factionstatueLine) +
                apiAddModCommand("factionspawnsite", factionspawnsiteLine) + apiAddModCommand("factionfuel", factionfuelLine) +
                apiAddModCommand("factionspawn", factionspawnLine) + apiAddModCommand("factionmonument", factionmonumentLine) +
                apiAddModCommand("factionmonumentrule", factionmonumentruleLine) +
                apiAddModCommand("factionmonumentevent", factionmonumenteventLine) +
                apiAddModCommand("factionplaneshift", factionplaneshiftLine) + apiAddModCommand("factionloyalty", factionloyaltyLine) +
                apiAddModCommand("factiongather", factiongatherLine) + apiAddModCommand("factiongateway", factiongatewayLine) +
                apiAddModCommand("factioncaravan", factioncaravanLine) + apiAddModCommand("factionhorrors", factionhorrorsLine) +
                apiAddModCommand("factionavoid", factionavoidLine) + apiAddModCommand("factionunits", factionunitsLine) +
                apiAddModCommand("factionpopulateterrain", factionpopulateterrainLine) +
                apiAddModCommand("factionplane", factionplaneLine) + apiAddModCommand("factionnews", factionnewsLine);
    writeResultLog(words == 32, "faction_words_installed", "words=%d of 32", words);
}
