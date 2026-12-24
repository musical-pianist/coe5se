#pragma once

static int unitNumberThroughSite(CallSite site, unsigned int rva, int unit) { return ((int (*)(int))siteEntry(site, GAME_PTR(rva)))(unit); }

static int unitPathLevelThroughSite(int unit, int path) {
    return ((int (*)(int, int))siteEntry(SITE_UNIT_PATH_LEVEL, GAME_PTR(RVA_UNIT_PATH_LEVEL)))(unit, path);
}
static int unitPathBonusThroughSite(int unit, int path) {
    return ((int (*)(int, int))siteEntry(SITE_UNIT_PATH_BONUS, GAME_PTR(RVA_UNIT_PATH_BONUS)))(unit, path);
}
static unsigned long long unitStateThroughSite(int unit) {
    return ((unsigned long long (*)(int))siteEntry(SITE_UNIT_STATE_FLAGS, GAME_PTR(RVA_UNIT_STATE_FLAGS)))(unit);
}
static int unitVisibleThroughSite(int player, int unit, int x, int y) {
    return ((int (*)(int, int, int, int))siteEntry(SITE_UNIT_VISIBLE_TO, GAME_PTR(RVA_UNIT_VISIBLE_TO)))(player, unit, x, y);
}

static int playerAbilityThroughSite(int player, int ability, int sum) {
    return ((int (*)(int, int, int))siteEntry(SITE_PLAYER_ABILITY, GAME_PTR(RVA_PLAYER_ABILITY)))(player, ability, sum);
}
static int resourceAvailableThroughSite(int player, int type, int x, int y) {
    return ((int (*)(int, int, int, int))siteEntry(SITE_RESOURCE_AVAILABLE, GAME_PTR(RVA_RESOURCE_AVAILABLE)))(player, type, x, y);
}
