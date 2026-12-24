#pragma once

#define SOCIETY_NAME_SIZE   0x34
#define SOCIETY_RECORD_SIZE 0xb4
#define SOCIETY_KEY_PARENT  0x140

static int forcedSociety, forcedSocietyMod;
static int (*societyKey)(int society, int key);
static int (*societyBox)(const char *title, const char *text) = okBox;

static const char *societyName(int society) { return (const char *)(gameBase + RVA_SOCIETY_TABLE) + (size_t)society * SOCIETY_RECORD_SIZE; }

static int societyOfName(const char *name) {
    for (int s = 1; s < SOCIETY_TABLE_MAX; s++)
        if (!strncasecmp(societyName(s), name, SOCIETY_NAME_SIZE)) return s;
    return 0;
}

static void forceSocietyLine(const char *args, int mod, int level) {
    if (level != 2) return;
    const char *p = args;
    char name[SOCIETY_NAME_SIZE];
    int len = readTagName(&p, name, sizeof name), society = len > 0 ? societyOfName(name) : 0;
    if (!len)
        refuseC5mLine("forcesociety", spellModName(mod), "no_name", "line=%d text=%.40s", G32(RVA_MOD_LINE), args);
    else if (!society)
        refuseC5mLine("forcesociety", spellModName(mod), "unknown_society", "line=%d text=%.40s", G32(RVA_MOD_LINE), args);
    else if (skipSpaces(&p), !isLineEnd(p))
        refuseC5mLine("forcesociety", spellModName(mod), "bad_value", "line=%d text=%.40s", G32(RVA_MOD_LINE), args);
    else {
        if (forcedSociety && forcedSociety != society)
            writeLogWarning("society_line_replaced", "society=%.51s mod=%s by=%.51s by_mod=%s reason=later_line", societyName(forcedSociety), spellModName(forcedSocietyMod),
                            societyName(society), spellModName(mod));
        forcedSociety = society, forcedSocietyMod = mod;
        writeLog("society_line_read", "society=%.51s number=%d mod=%s line=%d", societyName(society), society, spellModName(mod), G32(RVA_MOD_LINE));
    }
}

static void forcedSocietyBeforePass(int level) {
    if (level == 2) forcedSociety = forcedSocietyMod = 0;
}

static int forcedSocietyOnMap(void) { return *(const char *)(gameBase + RVA_LOADED_MAP_NAME) != 0; }

static int forcedSocietyRow(void) {
    int parent = *(const unsigned char *)(gameBase + RVA_SUBSOC) ? 0 : societyKey(forcedSociety, SOCIETY_KEY_PARENT);
    return parent > 0 && parent < SOCIETY_TABLE_MAX ? parent : forcedSociety;
}

static int (*nextForcedSocietyWait)(int block, int mode);
static int societyPicked = -1;
static int forcedSocietyWaitHook(int block, int mode) {
    if (!forcedSociety || forcedSocietyOnMap()) {
        societyPicked = -1;
        return nextForcedSocietyWait(block, mode);
    }
    int row = forcedSocietyRow();
    if (G16(RVA_SOCIETY) != row) {
        societyPicked = G16(RVA_SOCIETY);
        G16(RVA_SOCIETY) = (short)row;
        return MAP_SETTINGS_SOCIETY_FIRST + row;
    }
    int id = nextForcedSocietyWait(block, mode);
    if (id == MAP_SETTINGS_OK && societyPicked >= 0) G16(RVA_SOCIETY) = (short)societyPicked, societyPicked = -1;
    if (id < MAP_SETTINGS_SOCIETY_FIRST || id >= MAP_SETTINGS_SOCIETY_FIRST + SOCIETY_TABLE_MAX) return id;
    if (id != MAP_SETTINGS_SOCIETY_FIRST + row) {
        char text[256];
        snprintf(text, sizeof text, "Locked to %.51s by mod %.120s.", societyName(forcedSociety), spellModName(forcedSocietyMod));
        writeLog("society_pick_kept", "society=%d clicked=%d mod=%s", forcedSociety, id - MAP_SETTINGS_SOCIETY_FIRST, spellModName(forcedSocietyMod));
        societyBox("CoE5SE: Society locked", text);
    }
    return MAP_SETTINGS_SOCIETY_FIRST + row;
}

static void (*nextForcedSocietyCreatingWorld)(int kind, const char *text);
static void forcedSocietyCreatingWorldHook(int kind, const char *text) {
    nextForcedSocietyCreatingWorld(kind, text);
    if (!forcedSociety) return;
    int map = forcedSocietyOnMap(), was = G16(RVA_SOCIETY);
    if (!map) G16(RVA_SOCIETY) = (short)forcedSociety;
    writeLog("society_forced", "society=%d was=%d map_file=%d mod=%s", G16(RVA_SOCIETY), was, map, spellModName(forcedSocietyMod));
}

static void forcedSocietyInit(void) {
    societyKey = GAME_FN(int (*)(int, int), RVA_ROLL_SUB_SOCIETY);
    int wait = wrapSite(SITE_MAP_SETTINGS_WAIT, (void *)forcedSocietyWaitHook, (void **)&nextForcedSocietyWait);
    int world = wrapSite(SITE_NEW_WORLD_CREATING_WORLD, (void *)forcedSocietyCreatingWorldHook, (void **)&nextForcedSocietyCreatingWorld);
    writeResultLog(wait && world, "forced_society_installed", "screen=%d new_world=%d", wait, world);
    apiAddModCommand("forcesociety", forceSocietyLine);
}
