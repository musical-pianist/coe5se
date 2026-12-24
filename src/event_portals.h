#pragma once

// ---- Event portals -------------------------------------------------------------------------------
#define EVENT_PORTAL_DRAWS    1000
#define EVENT_ANY_PLANES_MIN  (-2)
#define TERRAIN_GATEWAY_FIRST 201
#define TERRAIN_GATEWAY_LAST  204
#define TERRAIN_GATEWAY_GONE  200

static int gamePortalFarSquare(int plane, int terrain, int *x, int *y) {
    return GAME_FN(int (*)(int, int, int *, int *), RVA_RANDOM_SQUARE_OF_TERRAIN)(plane, terrain, x, y);
}
static int gamePortalOtherEnd(int portal, int *x, int *y, int fromX, int fromY) {
    return GAME_FN(int (*)(int, int *, int *, int, int), RVA_RANDOM_PORTAL_EXIT)(portal, x, y, fromX, fromY);
}
static void gamePortalTerrain(int x, int y, int from, int to) {
    GAME_FN(int (*)(int, int, int, int, int, int), RVA_ALTER_TERRAIN)(-1, x, y, from, -1, to);
}
static void gamePortalRescan(void) { GAME_FN(void (*)(void), RVA_TERRAIN_PRESENT_RESCAN)(); }
static int (*eventPortalFarSquare)(int, int, int *, int *) = gamePortalFarSquare;
static int (*eventPortalOtherEnd)(int, int *, int *, int, int) = gamePortalOtherEnd;
static void (*eventPortalTerrain)(int, int, int, int) = gamePortalTerrain;
static void (*eventPortalRescan)(void) = gamePortalRescan;
static int (*eventPortalNumber)(void) = newPortalNumber;

static short *eventPortalAt(int x, int y) {
    if (x < 0 || y < 0 || x >= G32(RVA_MAP_DEPTH) || y >= G32(RVA_MAP_H) || x >= MAP_COLUMNS_MAX || y >= MAP_COLUMN_SQUARES) return NULL;
    return (short *)(squareRecordAt(x, y) + SQUARE_PORTAL);
}

static void openEventPortal(int x, int y, int plane, int terrain, const char *mod) {
    if (*eventPortalAt(x, y)) return;
    int farX = -1, farY = -1, found = 0;
    if (plane < 0 || (plane <= G32(RVA_LAST_PLANE) && planeField(plane, PLANE_W) > 0 && planeField(plane, PLANE_H) > 0))
        for (int i = 0; i < EVENT_PORTAL_DRAWS && !found; i++) {
            if (!eventPortalFarSquare(plane, terrain, &farX, &farY)) break;
            const short *there = eventPortalAt(farX, farY);
            found = there && !*there && (farX != x || farY != y);
        }
    if (!found) {
        writeLog("event_portal", "mod=%s result=no_far_square x=%d y=%d plane=%d terrain=%d line=%d", mod, x, y, plane, terrain, G32(RVA_MOD_LINE));
        return;
    }
    int number = eventPortalNumber();
    setPortalPair(x, y, farX, farY, 1, number);
    writeLog("event_portal", "mod=%s result=opened x=%d y=%d far_x=%d far_y=%d portal=%d", mod, x, y, farX, farY, number);
}

static int closePortalEnd(int x, int y) {
    int terrain = *(short *)(squareRecordAt(x, y) + SQUARE_TERRAIN_TYPE), gateway = terrain >= TERRAIN_GATEWAY_FIRST && terrain <= TERRAIN_GATEWAY_LAST;
    if (gateway) eventPortalTerrain(x, y, terrain, TERRAIN_GATEWAY_GONE);
    *eventPortalAt(x, y) = 0;
    return gateway;
}

static void closeEventPortal(int x, int y, const char *mod) {
    int number = abs(*eventPortalAt(x, y)), others = 0, otherX = -1, otherY = -1;
    if (!number) return;
    for (int sx = 0; sx < G32(RVA_MAP_DEPTH) && sx < MAP_COLUMNS_MAX; sx++)
        for (int sy = 0; sy < G32(RVA_MAP_H) && sy < MAP_COLUMN_SQUARES; sy++)
            if (abs(*eventPortalAt(sx, sy)) == number && (sx != x || sy != y)) others++, otherX = sx, otherY = sy;
    int gateways = closePortalEnd(x, y);
    if (others == 1) gateways += closePortalEnd(otherX, otherY);
    if (gateways) eventPortalRescan();
    writeLog("event_portal", "mod=%s result=closed x=%d y=%d portal=%d other_ends=%d closed=%d", mod, x, y, number, others, others == 1 ? 2 : 1);
}

static void moveEventThroughPortal(int x, int y) {
    int number = abs(*eventPortalAt(x, y)), toX, toY;
    if (!number || !eventPortalOtherEnd(number, &toX, &toY, x, y) || !eventPortalAt(toX, toY)) return;
    int *units = (int *)GAME_PTR(RVA_SQUARE_EVENT_B);
    units[toX * MAP_COLUMN_SQUARES + toY] = units[x * MAP_COLUMN_SQUARES + y];
    G32(RVA_EVENT_TARGET_X) = toX, G32(RVA_EVENT_TARGET_Y) = toY;
}

static const char *eventPortalWord(const char *line) {
    static const char *const WORDS[] = {"openportal", "closeportal", "portalloc"};
    size_t len = strcspn(line, " \t\r\n");
    for (size_t i = 0; i < sizeof WORDS / sizeof WORDS[0]; i++)
        if (spellWordIs(line, len, WORDS[i])) return WORDS[i];
    return NULL;
}

static int portalEventLine(const char *line, int level, const char *mod) {
    const char *word = eventPortalWord(line);
    if (!word || G32(RVA_EVENT_STATE) == 0) return 0;
    if (level != 3 || G32(RVA_EVENT_STATE) < 1) return 1;
    if (!mod[0]) mod = "-";
    if (G32(RVA_EVENT_STATE) != PLAYER_EVENT) {
        refuseC5mLine(word, mod, "not_in_squareevent", "line=%d", G32(RVA_MOD_LINE));
        return 1;
    }
    const char *p = line + strlen(word);
    long long plane = 0, terrain = 0;
    int open = word[0] == 'o';
    int read = !open || (readSpellNumber(&p, &plane) && readSpellNumber(&p, &terrain) && plane >= EVENT_ANY_PLANES_MIN && plane < planeTableRecords() &&
                         ((terrain >= TERRAIN_MATCH_CODE_MIN && terrain < TERRAIN_TABLE_MAX) || (terrain >= 10000 + TERRAIN_MATCH_CODE_MIN && terrain <= 11999)));
    skipSpaces(&p);
    if (!read || (!isLineEnd(p) && *p != '#')) {
        refuseC5mLine(word, mod, "bad_value", "line=%d text=%.60s", G32(RVA_MOD_LINE), line);
        return 1;
    }
    int x = G32(RVA_EVENT_TARGET_X), y = G32(RVA_EVENT_TARGET_Y);
    if (!eventPortalAt(x, y)) return 1;
    if (open) openEventPortal(x, y, (int)plane, (int)terrain, mod);
    else if (word[0] == 'c') closeEventPortal(x, y, mod);
    else moveEventThroughPortal(x, y);
    return 1;
}
