#pragma once

#define TERRAIN_DESERT        0x75
#define TERRAIN_SEA           0x1b
#define TERRAIN_DEEP_SEA      0x44
#define TERRAIN_ASH_FIELD     0x38
#define TERRAIN_FLAG_BURNABLE 0x2
#define TERRAIN_FLAGS_BUILDING                                                                                                                 \
    (1ull << 0 | 1ull << 19 | 1ull << 20 | 1ull << 23 | 1ull << 26 | 1ull << 32 | 1ull << 34 | 1ull << 35 | 1ull << 46 | 1ull << 48 | 1ull << 49 | \
     1ull << 59)
#define TERRAIN_FORT_WALLS    0x3fe00u
#define GROUND_UNDER_VERSION  1
#define GROUND_UNDER_SQUARES  (MAP_COLUMNS_MAX * MAP_COLUMN_SQUARES)

static const short TERRAINS_WITH_GROUND[] = {
    0,   27,  40,  41,  42,  43,  45,  46,  47,  48,  49,  50,  51,  52,  53,  55,  56,  66,  67,  68,  69,  70,  74,  75,  76,
    77,  97,  98,  107, 117, 119, 139, 150, 160, 168, 169, 170, 171, 172, 173, 178, 189, 194, 198, 205, 208, 221, 228, 233, 251, 254,
    260, 261, 262, 263, 265, 268, 269, 280, 281, 285, 287, 294, 305, 306, 307, 310, 311, 312, 331, 338, 346, 347, 350,
};
#define TERRAIN_GROUND_FLAGS (TERRAIN_FLAG_PORT | TERRAIN_FLAG_UG | TERRAIN_FLAG_JUNGLE | TERRAIN_FLAG_SWAMP)

static int terrainHasOwnGround(int terrain, unsigned long long flags) {
    if (flags & TERRAIN_GROUND_FLAGS) return 1;
    for (size_t i = 0; i < sizeof TERRAINS_WITH_GROUND / sizeof TERRAINS_WITH_GROUND[0]; i++)
        if (TERRAINS_WITH_GROUND[i] == terrain) return 1;
    return 0;
}

static void rebuildTerrainUnder(void) {
    int any = 0;
    for (int t = 0; t < TERRAIN_TABLE_MAX && !any && terrainUnderHooks > 0 && !mapEditorOpen; t++)
        any = terrainLooksAt[t] && terrainLooks[terrainLooksAt[t] - 1].ground >= 0;
    for (int t = 0; t < TERRAIN_TABLE_MAX; t++) {
        const TerrainLooks *looks = terrainLooksAt[t] ? &terrainLooks[terrainLooksAt[t] - 1] : NULL;
        unsigned long long flags = 0;
        if (any) memcpy(&flags, forestTerrainRecord(t) + TERRAIN_FLAGS, sizeof flags);
        terrainUnderAs[t] = !any                         ? -1
                          : looks && looks->ground >= 0  ? (short)t
                          : terrainHasOwnGround(t, flags) ? 0
                                                          : -1;
    }
}

static void clearGroundUnderEditor(void) {
    memset(squareGroundUnder, 0, sizeof squareGroundUnder);
    rebuildTerrainUnder();
}

static short *groundUnderAt(int x, int y) { return &squareGroundUnder[(size_t)x * MAP_COLUMN_SQUARES + (size_t)y]; }

static int swapGroundUnder(int x, int y, int under) {
    int was = *groundUnderAt(x, y);
    *groundUnderAt(x, y) = (short)under;
    return was;
}

static int groundUnderShown(int x, int y) {
    int terrain = forestSquareTerrain(x, y);
    if (terrain < 0 || terrain >= TERRAIN_TABLE_MAX) return 0;
    return terrainUnderAs[terrain] < 0 ? *groundUnderAt(x, y) : terrainUnderAs[terrain];
}

static int groundUnderDrawn(int x, int y) {
    int fromX = x - planeField(PLANE_ELYSIUM2, PLANE_X), fromY = y - planeField(PLANE_ELYSIUM2, PLANE_Y);
    if (fromX >= 0 && fromY >= 0 && fromX < planeField(PLANE_ELYSIUM2, PLANE_W) && fromY < planeField(PLANE_ELYSIUM2, PLANE_H)) {
        fromX += planeField(0, PLANE_X), fromY += planeField(0, PLANE_Y);
        if (fromX >= 0 && fromY >= 0 && fromX < MAP_COLUMNS_MAX && fromY < MAP_COLUMN_SQUARES) x = fromX, y = fromY;
    }
    return *groundUnderAt(x, y);
}

static int terrainGroundLooks(int x, int y) {
    short terrain;
    memcpy(&terrain, squareRecordAt(x, y) + SQUARE_TERRAIN_TYPE, 2);
    if (terrain < 0 || terrain >= TERRAIN_TABLE_MAX) return 0;
    int under = terrainUnderAs[terrain] < 0 ? groundUnderDrawn(x, y) : 0;
    return terrainLooksAt[under ? under : terrain];
}

static void noteGroundUnder(int x0, int y0, int w, int h) {
    if (terrainUnderHooks <= 0) return;
    for (int x = x0 < 0 ? 0 : x0; x < x0 + w && x < MAP_COLUMNS_MAX; x++)
        for (int y = y0 < 0 ? 0 : y0; y < y0 + h && y < MAP_COLUMN_SQUARES; y++) {
            short terrain;
            memcpy(&terrain, squareRecordAt(x, y) + SQUARE_TERRAIN_TYPE, 2);
            if (terrain >= 0 && terrain < TERRAIN_TABLE_MAX && terrainUnderAs[terrain] >= 0) *groundUnderAt(x, y) = terrainUnderAs[terrain];
        }
}

// ---- Burning: a square becomes its ground's terrain --------------------------------------------------
static void (*nextUnderRuin)(int player, int x, int y);
static int (*nextUnderAlter)(int player, int x, int y, int from, int from2, int to);
static int ruinGroundUnder;

static int isRuinFromLand(int to) {
    static const short FROM_LAND[] = {0, TERRAIN_SAVANNA, TERRAIN_DESERT, TERRAIN_SEA, TERRAIN_DEEP_SEA, TERRAIN_FROZEN_WASTE, TERRAIN_INFERNAL_WASTE,
                                      TERRAIN_ASH_FIELD, TERRAIN_ROCK_GROUND};
    for (size_t i = 0; i < sizeof FROM_LAND / sizeof FROM_LAND[0]; i++)
        if (FROM_LAND[i] == to) return 1;
    return 0;
}

static int isTerrainTrees(int terrain) {
    if (terrain < 0) return 0;
    unsigned long long flags;
    memcpy(&flags, forestTerrainRecord(terrain) + TERRAIN_FLAGS, sizeof flags);
    return (flags & (TERRAIN_FLAG_BURNABLE | TERRAIN_FLAG_FOREST | TERRAIN_FLAG_JUNGLE)) || terrain == TERRAIN_DEAD_FOREST || terrain == TERRAIN_SHADOW_WOOD;
}

static int isTerrainBuilding(int terrain) {
    const unsigned char *record = forestTerrainRecord(terrain);
    unsigned long long flags;
    unsigned fortParts;
    short people;
    memcpy(&flags, record + TERRAIN_FLAGS, sizeof flags);
    memcpy(&fortParts, record + TERRAIN_FORT_PARTS, sizeof fortParts);
    memcpy(&people, record + TERRAIN_SETTLEMENT, sizeof people);
    return (flags & TERRAIN_FLAGS_BUILDING) || (fortParts & TERRAIN_FORT_WALLS) || people > 0;
}

static int isGroundUnderLand(int under) {
    const TerrainLooks *looks = terrainLooksAt[under] ? &terrainLooks[terrainLooksAt[under] - 1] : NULL;
    return terrainDestroyTo(under) < 0 && !isTerrainTrees(under) && !isTerrainBuilding(under) &&
           !(looks && (isTerrainTrees(looks->ground) || isTerrainTrees(looks->decor)));
}

static void runRuinOnGround(void (*ruin)(int, int, int), int player, int x, int y) {
    int kept = ruinGroundUnder, terrain = forestSquareTerrain(x, y), under = groundUnderShown(x, y);
    ruinGroundUnder = under > 0 && under != terrain && terrainDestroyTo(terrain) < 0 && isGroundUnderLand(under) ? under : 0;
    ruin(player, x, y);
    ruinGroundUnder = kept;
}

static void groundUnderRuinHook(int player, int x, int y) { runRuinOnGround(nextUnderRuin, player, x, y); }

static void ruinSquareOnGround(int player, int x, int y) { runRuinOnGround(GAME_FN(void (*)(int, int, int), RVA_RUIN_SQUARE), player, x, y); }

static int groundUnderAlterHook(int player, int x, int y, int from, int from2, int to) {
    if (ruinGroundUnder > 0 && ruinGroundUnder <= G32(RVA_LAST_TERRAIN) && isRuinFromLand(to)) {
        writeLog("ground_under_ruined", "x=%d y=%d terrain=%d to=%d games=%d", x, y, forestSquareTerrain(x, y), ruinGroundUnder, to);
        to = ruinGroundUnder;
    }
    return nextUnderAlter(player, x, y, from, from2, to);
}

// ---- Terrains stored without the ground pass ---------------------------------------------------------
static void (*gameChangeTerrain)(int x, int y, int terrain);

static void groundUnderChangeHook(int x, int y, int terrain) {
    noteGroundUnder(x, y, 1, 1);
    gameChangeTerrain(x, y, terrain);
}

static void groundUnderNetTerrainHook(const char *text) {
    const unsigned char *packet;
    memcpy(&packet, GAME_PTR(RVA_NET_RECV_BUFFER), sizeof packet);
    int at = G32(RVA_NET_RECV_CURSOR);
    if (packet && at >= 0 && at + 6 <= G32(RVA_NET_RECV_LENGTH)) {
        short square[3];
        memcpy(square, packet + at, sizeof square);
        int x = square[0], y = square[1], terrain = square[2];
        if (x >= 0 && y >= 0 && x < G32(RVA_MAP_W) && y < G32(RVA_MAP_H) && terrain >= 0 && terrain <= G32(RVA_LAST_TERRAIN) && terrain < TERRAIN_TABLE_MAX) {
            noteGroundUnder(x, y, 1, 1);
            if (terrainUnderAs[terrain] >= 0 && terrainUnderAs[terrain] != *groundUnderAt(x, y)) {
                *groundUnderAt(x, y) = terrainUnderAs[terrain];
                writeLog("ground_under_teammate", "x=%d y=%d terrain=%d under=%d", x, y, terrain, *groundUnderAt(x, y));
            }
        }
    }
    GAME_FN(void (*)(const char *), RVA_TRACE)(text);
}

static void (*nextUnderUpkeep)(int player);
static void (*nextUnderClearBenefits)(int unit);
static int groundUnderInUpkeep;

static void groundUnderUpkeepHook(int player) {
    noteGroundUnder(0, 0, G32(RVA_MAP_W), G32(RVA_MAP_H));
    groundUnderInUpkeep = 1;
    nextUnderUpkeep(player);
    groundUnderInUpkeep = 0;
}

static void groundUnderClearBenefitsHook(int unit) {
    if (groundUnderInUpkeep && unit >= 0 && unit <= G32(RVA_UNIT_COUNT)) {
        size_t at = (size_t)unit * UNIT_SIZE;
        noteGroundUnder(G32(RVA_UNIT_X + at), G32(RVA_UNIT_X + 4 + at), 1, 1);
    }
    nextUnderClearBenefits(unit);
}

static u64 swapSquaresGround(u64 (*swap)(int, int, int, int), int x1, int y1, int x2, int y2) {
    int (*planeAt)(int, int) = GAME_FN(int (*)(int, int), RVA_PLANE_AT);
    if (terrainUnderHooks > 0 && planeAt(x1, y1) >= 0 && planeAt(x2, y2) >= 0) swapGroundUnder(x2, y2, swapGroundUnder(x1, y1, *groundUnderAt(x2, y2)));
    return swap(x1, y1, x2, y2);
}

static u64 (*nextUnderSwap)(int x1, int y1, int x2, int y2);
static u64 groundUnderSwapHook(int x1, int y1, int x2, int y2) { return swapSquaresGround(nextUnderSwap, x1, y1, x2, y2); }

static u64 swapSquaresWithGround(int x1, int y1, int x2, int y2) {
    return swapSquaresGround(GAME_FN(u64 (*)(int, int, int, int), RVA_SWAP_SQUARES), x1, y1, x2, y2);
}

// ---- Worlds and saves --------------------------------------------------------------------------------
static void groundUnderBuildHook(int fraction, const char *text) {
    memset(squareGroundUnder, 0, sizeof squareGroundUnder);
    GAME_FN(void (*)(int, const char *), RVA_PROGRESS_TEXT)(fraction, text);
}

static u64 (*nextUnderNewWorld)(u64);
static u64 groundUnderNewWorldHook(u64 mode) {
    u64 result = nextUnderNewWorld(mode);
    noteGroundUnder(0, 0, G32(RVA_MAP_W), G32(RVA_MAP_H));
    return result;
}

static void groundUnderPlacePlayerHook(int slot, int class, int scale) {
    noteGroundUnder(0, 0, G32(RVA_MAP_W), G32(RVA_MAP_H));
    GAME_FN(void (*)(int, int, int), RVA_PLACE_PLAYER)(slot, class, scale);
}

static int installTerrainUnderHooks(void) {
    if (terrainUnderHooks) return terrainUnderHooks > 0;
    void *change = gameBase + RVA_CHANGE_SQUARE_TERRAIN;
    int netTerrain = pointCustomPlaneCall(RVA_NET_RECV_TERRAIN_TRACE_CALL, RVA_TRACE, (void *)groundUnderNetTerrainHook, "net_recv_terrain");
#ifdef __APPLE__
    netTerrain &= pointCustomPlaneCall(RVA_NET_RECV_TERRAIN_TRACE_CALL_2, RVA_TRACE, (void *)groundUnderNetTerrainHook, "net_recv_terrain_2");
#endif
    int ok = wrapSite(SITE_PLAY_GAME_NEW_WORLD, (void *)groundUnderNewWorldHook, (void **)&nextUnderNewWorld) +
             wrapSite(SITE_RUIN_SQUARE, (void *)groundUnderRuinHook, (void **)&nextUnderRuin) +
             wrapSite(SITE_ALTER_TERRAIN, (void *)groundUnderAlterHook, (void **)&nextUnderAlter) +
             wrapSite(SITE_TURN_UNIT_UPKEEP, (void *)groundUnderUpkeepHook, (void **)&nextUnderUpkeep) +
             wrapSite(SITE_UNIT_CLEAR_BENEFITS, (void *)groundUnderClearBenefitsHook, (void **)&nextUnderClearBenefits) +
             wrapSite(SITE_SWAP_SQUARES, (void *)groundUnderSwapHook, (void **)&nextUnderSwap) +
             pointCustomPlaneCall(RVA_NEW_WORLD_PLACE_PLAYER_CALL, RVA_PLACE_PLAYER, (void *)groundUnderPlacePlayerHook, "new_world_place_player") +
             pointCustomPlaneCall(RVA_NEW_WORLD_BUILD_CALL, RVA_PROGRESS_TEXT, (void *)groundUnderBuildHook, "new_world_build") + netTerrain +
             (fanpatchHookCreate(change, (void *)groundUnderChangeHook, (void **)&gameChangeTerrain) && fanpatchHookEnable(change, 1));
    terrainUnderHooks = ok == 10 ? 1 : -1;
    writeResultLog(ok == 10, "terrain_under_hooks_installed", "ok=%d of 10", ok);
    return terrainUnderHooks > 0;
}

static int groundUnderWritten(int at) {
    int under = squareGroundUnder[at];
    if (!under || terrainUnderAs[under] != under) return 0;
    short terrain;
    memcpy(&terrain, squareRecordAt(at / MAP_COLUMN_SQUARES, at % MAP_COLUMN_SQUARES) + SQUARE_TERRAIN_TYPE, 2);
    return terrain >= 0 && terrain < TERRAIN_TABLE_MAX && terrainUnderAs[terrain] < 0 ? under : 0;
}

static void addGroundUnderChunk(SaveList *list) {
    if (saveTailPlayer >= 0 || terrainUnderHooks <= 0) return;
    static short place[TERRAIN_TABLE_MAX];
    memset(place, 0, sizeof place);
    int terrains = 0, runs = 0, squares = 0;
    for (int i = 0, last = 0; i < GROUND_UNDER_SQUARES; i++) {
        int under = groundUnderWritten(i);
        if (under && !place[under]) place[under] = (short)++terrains;
        runs += under && (under != last || i % MAP_COLUMN_SQUARES == 0);
        squares += under != 0;
        last = under;
    }
    if (!runs) return;
    SaveBuffer chunk = {0};
    saveBufferInt(&chunk, GROUND_UNDER_VERSION);
    saveBufferInt(&chunk, terrains);
    for (int n = 1; n <= terrains; n++)
        for (int t = 0; t < TERRAIN_TABLE_MAX; t++)
            if (place[t] == n) {
                char name[TERRAIN_NAME_SIZE + 1] = "";
                memcpy(name, forestTerrainRecord(t), TERRAIN_NAME_SIZE);
                saveBufferInt(&chunk, t);
                saveBufferString(&chunk, name);
            }
    saveBufferInt(&chunk, runs);
    for (int i = 0; i < GROUND_UNDER_SQUARES;) {
        int under = groundUnderWritten(i), length = 1;
        while (under && (i + length) % MAP_COLUMN_SQUARES && groundUnderWritten(i + length) == under) length++;
        if (under) saveBufferInt(&chunk, i), saveBufferInt(&chunk, length), saveBufferInt(&chunk, place[under] - 1);
        i += length;
    }
    writeLog("ground_under_written", "terrains=%d runs=%d squares=%d bytes=%zu", terrains, runs, squares, chunk.size);
    saveListAdd(list, SAVE_TAG_GRND, &chunk);
}

static int findGroundUnderTerrain(int number, const char *name) {
    for (int t = -1; t < TERRAIN_TABLE_MAX; t++) {
        int at = t < 0 ? number : t;
        if (at > 0 && at < TERRAIN_TABLE_MAX && terrainUnderAs[at] == at && recordNameIs(forestTerrainRecord(at), TERRAIN_NAME_SIZE, name)) return at;
    }
    return 0;
}

static void useGroundUnderChunk(const SaveChunk *chunk, SaveFile kind) {
    if (kind != SAVE_FILE_SAVE) return;
    memset(squareGroundUnder, 0, sizeof squareGroundUnder);
    static short terrains[TERRAIN_TABLE_MAX];
    int count = 0, runs = 0, squares = 0, dropped = 0, bad = 0;
    if (chunk) {
        SaveCursor c = {chunk->payload, chunk->payload + chunk->size, 0};
        int version = saveCursorInt(&c);
        count = saveCursorInt(&c);
        bad = c.failed || version != GROUND_UNDER_VERSION || count < 0 || count > TERRAIN_TABLE_MAX;
        for (int i = 0; !bad && i < count; i++) {
            char name[SAVE_STRING_MAX + 1];
            int number = saveCursorInt(&c);
            saveCursorString(&c, name, sizeof name);
            terrains[i] = (short)(c.failed ? 0 : findGroundUnderTerrain(number, name));
            if (!c.failed && !terrains[i]) dropped++, writeLogWarning("ground_under_dropped", "reason=no_such_terrain name=%.79s number=%d", name, number);
        }
        if (!bad) runs = saveCursorInt(&c);
        for (int i = 0; !bad && !c.failed && i < runs; i++) {
            int at = saveCursorInt(&c), length = saveCursorInt(&c), n = saveCursorInt(&c);
            if (c.failed || at < 0 || length < 1 || at >= GROUND_UNDER_SQUARES || length > GROUND_UNDER_SQUARES - at || n < 0 || n >= count) bad = 1;
            for (int k = 0; !bad && k < length; k++) squareGroundUnder[at + k] = terrains[n];
            if (!bad && terrains[n]) squares += length;
        }
        bad |= c.failed;
        if (bad) memset(squareGroundUnder, 0, sizeof squareGroundUnder);
        writeResultLog(!bad, "ground_under_read", "result=%s terrains=%d runs=%d squares=%d dropped=%d", bad ? "bad_chunk" : "read", count, runs, squares, dropped);
    }
    noteGroundUnder(0, 0, G32(RVA_MAP_W), G32(RVA_MAP_H));
}
