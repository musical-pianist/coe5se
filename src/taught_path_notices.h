#pragma once

#define PATH_NOTICE_TITLE  "CoE5SE: Magic path not gained"
#define PATH_NOTICES_MAX   16
#define PATH_NOTICE_SIZE   256
static const char EVENT_SOURCE[] = "an event";

static struct { int player; char text[PATH_NOTICE_SIZE]; } pathNotices[PATH_NOTICES_MAX];
static int pathNoticeCount;

static const char *gameShownUnitName(int unit) { return GAME_FN(const char *(*)(int), RVA_UNIT_SHOWN_NAME)(unit); }
static int gamePathMessage(int player, int x, int y, const char *title, const char *text) {
    return ((AddMessageFn)(gameBase + RVA_ADD_MESSAGE))(-1, player, x, y, MESSAGE_KIND_SQUARE, 0, title, "%s", text);
}
static const char *(*shownUnitName)(int unit) = gameShownUnitName;
static int (*sendPathMessage)(int player, int x, int y, const char *title, const char *text) = gamePathMessage;
static int (*showPathBox)(const char *title, const char *text) = okBox;

static int playsTurnHere(int player) {
    NetRole role = netRoleNow();
    if (role == NET_ROLE_HOST || role == NET_ROLE_OFFICIAL || (role == NET_ROLE_CLIENT && !netClientInTurn)) return 0;
    int active, controller = activeTurnController(&active);
    return player >= 0 && active == player && controller == CONTROLLER_HUMAN;
}

static void noticeFullPaths(int unit, int key, const char *source, int inEvent) {
    NetRole role = netRoleNow();
    if (luaCodeRunning || role == NET_ROLE_OFFICIAL || *(const unsigned char *)GAME_PTR(RVA_IN_BATTLE) || replayLoadingUnits()) return;
    int player = (short)G16(RVA_UNIT_PLAYER + (size_t)unit * UNIT_SIZE), path = taughtPathKeys[key].number;
    UnitAttackRow rows[MONSTER_ATTACK_MAX];
    int count = unitOwnSpellRows(unit, rows), paths = countSpellRowPaths(rows, count);
    if (count >= 0 && paths < UNIT_PATHS_MAX) paths = countSpellRowPaths(rows, unitSpellRows(unit, rows));
    if (player < 0 || player >= playerSlotCount() || path < 0 || count < 0) return;
    char text[PATH_NOTICE_SIZE];
    char most[16] = "";
    if (paths <= UNIT_PATHS_MAX) snprintf(most, sizeof most, "of %d ", UNIT_PATHS_MAX);
    snprintf(text, sizeof text, "%.60s has %d %smagic paths. %.40s from %.60s has no effect.", shownUnitName(unit), paths, most, spellPathNames()[path], source);
    if (inEvent || !playsTurnHere(player)) {
        int row = sendPathMessage(player, G32(RVA_UNIT_X + (size_t)unit * UNIT_SIZE), G32(RVA_UNIT_X + 4 + (size_t)unit * UNIT_SIZE), PATH_NOTICE_TITLE, text);
        writeLog("taught_path_notice", "shown=%s player=%d unit=%d path=%d", row < 0 ? "none" : "message", player, unit, path);
        return;
    }
    for (int i = 0; i < pathNoticeCount; i++)
        if (pathNotices[i].player == player && !strcmp(pathNotices[i].text, text)) return;
    if (pathNoticeCount == PATH_NOTICES_MAX) return;
    pathNotices[pathNoticeCount].player = player;
    snprintf(pathNotices[pathNoticeCount++].text, PATH_NOTICE_SIZE, "%s", text);
}

static void forgetPathNotices(void) { pathNoticeCount = 0; }
static void settleItemsGoneInFight(void);

static void showPathNotices(void) {
    forgetUpgradedUnit();
    settleItemsGoneInFight();
    if (!pathNoticeCount || luaCodeRunning || !playsTurnHere(G32(RVA_ACTIVE_PLAYER))) return;
    int player = G32(RVA_ACTIVE_PLAYER), left = 0, lines = 0;
    size_t n = 0;
    char text[PATH_NOTICES_MAX * PATH_NOTICE_SIZE] = "";
    for (int i = 0; i < pathNoticeCount; i++) {
        if (pathNotices[i].player != player) {
            pathNotices[left++] = pathNotices[i];
            continue;
        }
        appendText(text, sizeof text, &n, "%s%s", lines++ ? "\n" : "", pathNotices[i].text);
    }
    pathNoticeCount = left;
    if (!lines) return;
    writeLog("taught_path_notice", "shown=box player=%d lines=%d", player, lines);
    showPathBox(PATH_NOTICE_TITLE, text);
}
