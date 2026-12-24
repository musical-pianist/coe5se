// ---- What a content word's number may be --------------------------------------------------------------
#pragma once

enum {
    NUMBER_NONE,
    NUMBER_ANY,
    NUMBER_BUT,
    NUMBER_RANGE,
    NUMBER_TERRAIN,
    NUMBER_TERRAIN_CODE,
    NUMBER_PLANE,
    NUMBER_PLAYER,
    NUMBER_SOUND,
    NUMBER_SCHOOL,
    NUMBER_SCHOOL_ID,
    NUMBER_NAME_LIST,
    NUMBER_LEVEL,
    NUMBER_MONSTER,
    NUMBER_RITUAL,
    NUMBER_READER,
};

typedef struct {
    unsigned char rule;
    const char *kinds;
    unsigned char place;
    int min, max;
    const char *words;
} ContentNumber;

static const char CONTENT_KIND_LETTERS[] = "MWICTR";

#define CONTENT_LEVEL_DRAWN  3
#define CONTENT_LEVEL_LAST   9
#define CONTENT_COUNT_MAX    1000
#define CONTENT_GOLD_MAX     1000000
#define CONTENT_DIE_MAX      100000
#define CONTENT_BODIES_MAX   1000000
#define CONTENT_CLOUD_MAX    0x600
#define CONTENT_RADIUS_MAX   10000
#define CONTENT_SOUNDS       250
#define CONTENT_NAME_LIST_FROM 100
#define CONTENT_LIFEFORCE_RADIUS 160
#define CONTENT_BATMAPS      0x34

static const ContentNumber CONTENT_NUMBERS[] = {
    {NUMBER_ANY, "MIR", 0, 0, 0,
     "classcost leadership localleadership randomitem randomweapon randommisc randomrare indepitem magicboost pathboost mr awe armytrainer "
     "more1spells more2spells more3spells eatvillage morale str shardexpl trample tramplexsize acidblood shockaura fireaura coldaura poisonaura "
     "poisonspikes aihold eatdead eatdeadcap scrycost unique immortalap digest incorporate hpoverflow airshield extraeyes vengeance alone saner "
     "sensedead hideanimals releasephant noplanecamo iceprot melt voidsanity planeshift releasespell fear goldcarrier ironcarrier "
     "riverdmg rebate makeruin meleeambush mirrorammo affres fireres coldres shockres poisonres acidres growtime coldheal localironbonus "
     "localgoldbonus neverturn aigoldrally thrallhunt putridexpl aimaxshop maxsum farsight changetemp spread setcreator statue "
     "forestheart likestoburn gold iron relics hands fungi herbs weed lifeforce trade reanimate spawn1d6mon spawn2d6mon mindexpl limitgold "
     "limitiron reformdestroy deployoutside hadesres colonymsg spellrange goldbonus ironbonus tradebonus "
     "diseaseshield darkbless petriaura combustionaura varregen mirrorimages confusionaura tunnelmove wanderrest wandermaxdist "
     "kobold dragon lairgoldpen siegetunnel evasion burnforest chopforest primable awakentrees awakenfungus fungus "
     "limittrade primal pickupanimals slimeshield transport airbreather vassal terraformch reform desolator rank seduceaura displaced "
     "poisonexpl fireexpl montag ctrlchance libmastery sleeper snowsleeper deepsleeper goblin maxsinners expendable startinsanity tangleres "
     "dmgonterrbonus extracost ape farsightsea voidship"},
    {NUMBER_BUT, "M", 0, -100, 0, "drawsize"},
    {NUMBER_ANY, "IR", 0, 0, 0, "drawsize"},
    {NUMBER_ANY, "MIR", 0, 0, 0,
     "motherspawn look mirror revertmirror phantasm defiler scourgedefiler madcultist primalcult ship wander indwander infwander hadeswander "
     "celwander revertowner wanderattack"},
    {NUMBER_ANY, "MIR", 0, 0, 0,
     "gatherherbs gatherfungus gathersacr gatherhands gatherweed gathergems gatheranygems seegems gatherrelics gatherlifeforce troll "
     "ainofollower stonebeing noeyes maptele autoastrology twistfate terrstealthinv holyvengeance greedy brigand pickupbrigands adventurer "
     "pickupadvent partyleader falselife nodrop summoning reducetown destroyterr castertarg trollifyloc centerloc closewin nomonreq "
     "nomonhomereq sacrscale updatehome farsummon nomonmasteryreq nomonelysiumreq centercaster unfollowtarg simulacrum forgetrits movehome "
     "forgetcurrit ritequipall ainosimul nomonworldreq nomonplayerreq monworldreq monplayerreq raisedead raiseanimals"},
    {NUMBER_ANY, "MIR", 0, 0, 0,
     "defctrl specpow newrit levelreq squarespec teleportloc resrestrict resreq transformtarg bentarg apcost rebatelvl benrestrict gainbless "
     "mirrortarg setfx cureoneaff killtarg levelup levelupmon sum0chance sum1chance sum2chance sum3chance sum4chance sum0snow failplayer "
     "randomloc chooseloc promotion enchherereq newspell1 newspell2 newspell3 nofortreq fortreq bentargvar bentargall hasportalreq "
     "noportalreq gaindarkbless multiplane montarg maxcast homereq fewmonreq ornext ornext2 ornext3 ornext4 ornext5 minmonreq homecitreq "
     "insanity afftarg ritmaxrange clearsquarespec seasonreq aiwhere aialways airare aiweakonly aitarg ainotnearhome aiapprspam airestrig "
     "aimaxcast castcount turncastcount planereq noplanereq aionlyplane"},
    {NUMBER_MONSTER, "MIR", 0, 0, 0,
     "growhp shrinkhp firstshape secondshape lookslike growoffs landshape watershape spawnoffs split mastery elysiumshape celestialshape "
     "skyshape agarthashape infernoshape hadesshape aztlanshape primalshape elementalshape voidshape"},
    {NUMBER_TERRAIN_CODE, "MIR", 0, 0, 0,
     "reformloc growterr colonyterr terraformfrom healonterr terrstealth dmgonterr likesterr lovesterr hatesterr terrboost terrscale50 "
     "chooseterrloc randterrloc randnewloc setvar newlocplanes rebateterr20 rebateterr50 portalroom nonearby1req nonearby3req nonearby5req "
     "nonearby7req nonearby99req nearby1req nearby3req nearby5req nearby7req nearby99req enchreqterr updhomeifterr ainothere ainotclose1 "
     "ainotclose2 ainotclose3"},
    {NUMBER_TERRAIN_CODE, "C", 0, 0, 0, "classcitterr hometerr reqterr"},
    {NUMBER_TERRAIN_CODE, "R", 0, 0, 0, "terr"},
    {NUMBER_TERRAIN_CODE, "CT", 1, 0, 0, "recterr"},
    {NUMBER_TERRAIN, "MIR", 0, 0, 0, "makecolony terraformto alterloc"},
    {NUMBER_TERRAIN, "C", 0, 0, 0, "createcit"},
    {NUMBER_TERRAIN, "C", 1, 0, 0, "addstartterr"},
    {NUMBER_TERRAIN, "T", 0, 0, 0, "destroyto"},
    {NUMBER_TERRAIN, "G", 1, 0, 0, "addterr remterr"},
    {NUMBER_RANGE, "T", 1, 0, TERRAIN_TABLE_MAX - 1, "selectterr"},
    {NUMBER_PLANE, "MIR", 0, INT_MIN, 0, "homeplane"},
    {NUMBER_PLANE, "MIR", 0, -2, 0, "setplane"},
    {NUMBER_PLANE, "MIR", 0, -PLANE_ELYSIUM2, 0, "planeloc"},
    {NUMBER_PLANE, "MIR", 0, 0, 0, "planeswap"},
    {NUMBER_PLANE, "C", 0, 0, 0, "startplane"},
    {NUMBER_READER, "MI", 1, 0, 0, "reformplane banishplane"},
    {NUMBER_PLAYER, "MIR", 0, -1, 0, "setplayer promplayer"},
    {NUMBER_RANGE, "MIR", 0, INT_MIN, CONTENT_CLOUD_MAX, "poisoncloud diseasecloud desolcloud"},
    {NUMBER_RANGE, "MIR", 0, INT_MIN, CONTENT_RADIUS_MAX, "scry scryloc"},
    {NUMBER_RANGE, "MIR", 0, INT_MIN, CONTENT_RADIUS_MAX, "scatterscry"},
    {NUMBER_RANGE, "MIR", 0, INT_MIN, CONTENT_COUNT_MAX, "slavehunt satyrspawn harpyspawn centspawn minospawn releaserate primifier"},
    {NUMBER_RANGE, "MIR", 0, INT_MIN, 100 * CONTENT_COUNT_MAX, "spawnmon spawnmonaway sitepopboost minorstartaff"},
    {NUMBER_RANGE, "MIR", 0, INT_MIN, CONTENT_BODIES_MAX, "absorbdead"},
    {NUMBER_RANGE, "MIR", 0, INT_MIN, 1000, "varcost"},
    {NUMBER_RANGE, "MIR", 0, -1, RITUAL_EFFECT_ID_COUNT - 1, "aipowcom1 aipowcom2 aipowcom3 selectfx fxreq nofxherereq rebatefx25 rebatefx50 choosefxtarg"},
    {NUMBER_RANGE, "MIR", 0, 0, 9999, "seteventvar cleareventvar addeventvar subeventvar eventvarreq noeventvarreq"},
    {NUMBER_RANGE, "MIR", 0, 0, SHRT_MAX, "makeportal squareench"},
    {NUMBER_RANGE, "MIR", 0, -1, SHRT_MAX, "fillmirror"},
    {NUMBER_RANGE, "MIR", 0, SHRT_MIN, SHRT_MAX, "putcorpses"},
    {NUMBER_RITUAL, "R", 0, 0, 0, "gainrit"},
    {NUMBER_RANGE, "MI", 0, SHRT_MIN, SHRT_MAX, "gainrit"},
    {NUMBER_SOUND, "MIR", 0, 0, 0, "soundfx"},
    {NUMBER_NAME_LIST, "MIR", 0, 0, 0, "nametype"},
    {NUMBER_RANGE, "M", 1, 0, SHRT_MAX, "nametype"},
    {NUMBER_SCHOOL_ID, "MIR", 0, 0, 0, "allrit"},
    {NUMBER_SCHOOL, "MI", 1, -1, 0, "allrit"},
    {NUMBER_SCHOOL, "M", 1, INT_MIN, 0, "power"},
    {NUMBER_RANGE, "M", 2, 0, CONTENT_LEVEL_LAST, "power"},
    {NUMBER_RANGE, "M", 1, 1, SHRT_MAX, "hp str mor mr"},
    {NUMBER_RANGE, "M", 1, SHRT_MIN, SHRT_MAX, "armor"},
    {NUMBER_RANGE, "M", 1, -1, 1, "rank"},
    {NUMBER_ANY, "M", 1, 0, 0,
     "meleeweapon meleeweaponbonus meleeweaponspec meleeweaponlong meleeweapon50s rangedweapon rangedweaponbonus rangedweapon25 rangedweapon50 "
     "rangedweapon50s rangedweapon50x siegeweapon assassinweapon prebatweapon"},
    {NUMBER_READER, "M", 1, 0, 0, "spellweapon spellweapon50 spellweapon50s spellweaponbonus spellweaponsingle"},
    {NUMBER_RANGE, "M", 2, 1, CONTENT_LEVEL_LAST, "spellweapon spellweapon50 spellweapon50s spellweaponbonus spellweaponsingle"},
    {NUMBER_ANY, "W", 0, 0, 0, "flymode init trgrank sndvol"},
    {NUMBER_READER, "W", 0, 0, 0, "dmg dmgtype nextdmg"},
    {NUMBER_RANGE, "W", 1, SCHAR_MIN, SCHAR_MAX, "range"},
    {NUMBER_READER, "W", 0, 0, 0, "aoe look flylook nextalwayswep"},
    {NUMBER_SOUND, "W", 0, 0, 0, "sound flysound reloadsnd"},
    {NUMBER_ANY, "I", 0, 0, 0, "armor hp protection rarity makeaff makeben"},
    {NUMBER_READER, "I", 0, 0, 0, "itemwep type"},
    {NUMBER_READER, "I", 1, 0, 0, "combatsum combatspell"},
    {NUMBER_LEVEL, "R", 0, 0, CONTENT_LEVEL_LAST, "level"},
    {NUMBER_SCHOOL, "R", 1, 1, 0, "ritpow"},
    {NUMBER_RANGE, "R", 1, 0, SHOP_COST_COUNT - 1, "cost"},
    {NUMBER_RANGE, "R", 2, 0, CONTENT_BODIES_MAX, "cost"},
    {NUMBER_ANY, "R", 2, 0, 0, "gainrit"},
    {NUMBER_ANY, "C", 0, 0, 0,
     "classforestcit classminecit classwoodencit goldbonus ironbonus tradebonus likescoast likesnorth likessouth mercboost otherplanar "
     "recasschance recherochance recwizchance stdtroops"},
    {NUMBER_RANGE, "C", 0, -1, 2, "aiclass"},
    {NUMBER_RANGE, "C", 0, 0, 1000, "humancost mercpricemult"},
    {NUMBER_SOUND, "C", 0, 0, 0, "classtune"},
    {NUMBER_RANGE, "CT", 2, -1, INT_MAX, "addunitrec addmercrec addcomrec"},
    {NUMBER_RANGE, "CT", 3, 1, CONTENT_COUNT_MAX, "addunitrec addmercrec"},
    {NUMBER_RANGE, "CT", 4, 0, CONTENT_GOLD_MAX, "addunitrec addmercrec"},
    {NUMBER_RANGE, "CT", 5, 0, CONTENT_DIE_MAX, "addunitrec addmercrec"},
    {NUMBER_RANGE, "CT", 6, 0, CONTENT_GOLD_MAX, "addunitrec addmercrec"},
    {NUMBER_RANGE, "CT", 3, 0, CONTENT_GOLD_MAX, "addcomrec"},
    {NUMBER_RANGE, "CT", 4, 0, CONTENT_DIE_MAX, "addcomrec"},
    {NUMBER_RANGE, "CT", 5, 0, CONTENT_GOLD_MAX, "addcomrec"},
    {NUMBER_RANGE, "CT", 1, 0, SHOP_COST_COUNT - 1, "recxcost"},
    {NUMBER_RANGE, "CT", 2, 0, SHRT_MAX, "recxcost"},
    {NUMBER_READER, "CT", 1, 0, 0, "priestrec"},
    {NUMBER_RANGE, "C", 2, 1, CONTENT_COUNT_MAX, "addstartunits"},
    {NUMBER_ANY, "T", 0, 0, 0, "bonusrelics mistrare ritrebate"},
    {NUMBER_RANGE, "T", 1, SHRT_MIN, SHRT_MAX, "gems gold hands herbs iron pop sacr trade weed"},
    {NUMBER_ANY, "T", 0, 0, 0, "fungus"},
    {NUMBER_RANGE, "T", 1, SHRT_MIN, CONTENT_COUNT_MAX, "fungus"},
    {NUMBER_RANGE, "T", 0, -CONTENT_LIFEFORCE_RADIUS, SHRT_MAX, "lifeforce"},
    {NUMBER_RANGE, "T", 0, 1, SCHAR_MAX, "apcost"},
    {NUMBER_RANGE, "T", 0, 0, SCHAR_MAX, "dead"},
    {NUMBER_RANGE, "T", 1, 0, CONTENT_BATMAPS, "batmap"},
    {NUMBER_RANGE, "", 1, 0, PLAYER_SLOTS_GAME - 1, "playercolor"},
    {NUMBER_RANGE, "", 2, 0, 255, "playercolor"},
    {NUMBER_RANGE, "", 3, 0, 255, "playercolor"},
    {NUMBER_RANGE, "", 4, 0, 255, "playercolor"},
    {NUMBER_RANGE, "", 1, 0, CONTENT_SOUNDS - 1, "sampleismusic sampleisloopmusic sample"},
    {NUMBER_RANGE, "", 1, 0, 2, "fontfile"},
    {NUMBER_ANY, "E", 1, 0, 0,
     "addresources addvar aiplayer alterterrain armyowner chance changeowner class copyvar cureoneaff gainxp hasaffunithere hascom hascomhere "
     "hasitem hasitemhere hasunit hasunithere holdit humanplayer killunit makeaff makeben message minanimalcorpses mincorpses minhumancorpses "
     "minhumanoidcorpses minterrains minturnnbr minunits minunitshere newunits ownsloc ownsloctarg plane player promote promoteunits randitem "
     "randmisc removecorpses removehumanoidcorpses reveal scatterloc season seasonleft setloc setvar squareowner turnnbr varequal vargreater "
     "varlesser varvarequal varvargreater varvarlesser"},
    {NUMBER_ANY, "E", 2, 0, 0,
     "addresources copyvar hasaffunithere minterrains minunits minunitshere promoteunits reveal setloc varequal vargreater varlesser varvarequal "
     "varvargreater varvarlesser"},
    {NUMBER_ANY, "E", 3, 0, 0, "minterrains minunits reveal"},
    {NUMBER_TERRAIN_CODE, "E", 1, 0, 0, "terrain"},
    {NUMBER_TERRAIN_CODE, "E", 2, 0, 0, "ownsloc ownsloctarg randloc"},
    {NUMBER_PLANE, "E", 1, INT_MIN, 0, "randloc"},
    {NUMBER_RANGE, "E", 3, -CONTENT_BODIES_MAX, CONTENT_BODIES_MAX, "addresources"},
    {NUMBER_RANGE, "E", 1, INT_MIN, 0, "removeanimalcorpses"},
    {NUMBER_RANGE, "E", 2, SHRT_MIN, SHRT_MAX, "setvar addvar"},
    {NUMBER_READER, "E", 1, 0, 0, "openportal putcorpses spellweapon setting"},
    {NUMBER_READER, "E", 2, 0, 0, "openportal"},
    {NUMBER_ANY, "MR", 2, 0, 0, "selectmonster newmonster selectritual newritual"},
    {NUMBER_READER, "G", 1, 0, 0, "selectterrgroup"},
    {NUMBER_READER, "P", 1, 0, 0, "selectspellpath"},
};

static int wordsHold(const char *words, const char *word) {
    size_t n = strlen(word);
    for (const char *at = words; n && (at = strstr(at, word)); at += n)
        if ((at == words || at[-1] == ' ') && (at[n] == ' ' || !at[n])) return 1;
    return 0;
}

static const ContentNumber *contentNumberRow(char letter, const char *word, int place) {
    for (size_t i = 0; i < sizeof CONTENT_NUMBERS / sizeof CONTENT_NUMBERS[0]; i++) {
        const ContentNumber *row = &CONTENT_NUMBERS[i];
        if (row->place == place && (letter ? strchr(row->kinds, letter) != NULL : !row->kinds[0]) && wordsHold(row->words, word)) return row;
    }
    return NULL;
}

static int lastPlaneNumber(void) { return G32(RVA_LAST_PLANE) >= 0 ? G32(RVA_LAST_PLANE) : PLANE_ELYSIUM2 + customPlaneCount; }

static int isSoundNumber(long long sound) {
    if (sound < 0) return 1;
    const char *file = (const char *)GAME_PTR(RVA_SAMPLE_TABLE) + (size_t)(sound < CONTENT_SOUNDS ? sound : 0) * SAMPLE_SIZE;
    return sound < CONTENT_SOUNDS && sound <= G32(RVA_SAMPLE_HIGHEST) && file[0] && strcmp(file, "xxx") && strcmp(file, "end");
}

static int contentNumberTakes(const ContentNumber *row, long long value, long long *min, long long *max) {
    int schools = G32(RVA_RITPOW_COUNT) - MONSTER_ABILITY_POWER_BASE;
    *min = row ? row->min : 0, *max = row ? row->max : 0;
    switch (row ? row->rule : NUMBER_NONE) {
    case NUMBER_NONE: return 0;
    case NUMBER_RANGE: case NUMBER_LEVEL: break;
    case NUMBER_BUT: *min = INT_MIN, *max = INT_MAX; return value != row->min;
    case NUMBER_TERRAIN: *max = G32(RVA_LAST_TERRAIN); break;
    case NUMBER_TERRAIN_CODE: *min = TERRAIN_MATCH_CODE_MIN, *max = TERRAIN_TABLE_MAX - 1; return isTerrainMatchCode(value);
    case NUMBER_PLANE: *max = lastPlaneNumber(); break;
    case NUMBER_PLAYER: *max = playerSlotCount() - 1; break;
    case NUMBER_SOUND: *min = -1, *max = G32(RVA_SAMPLE_HIGHEST); return isSoundNumber(value);
    case NUMBER_SCHOOL:
        *min = row->min == INT_MIN ? 1 - schools : row->min, *max = schools;
        if (row->min > 0 && value > MONSTER_ABILITY_POWER_BASE) return value <= G32(RVA_RITPOW_COUNT);
        return value >= *min && value <= *max && (value || row->min == INT_MIN);
    case NUMBER_SCHOOL_ID: *min = -1, *max = G32(RVA_RITPOW_COUNT); return value >= *min && value <= *max && (value <= 0 || value > MONSTER_ABILITY_POWER_BASE);
    case NUMBER_NAME_LIST: *max = INT_MAX; return !value || value >= CONTENT_NAME_LIST_FROM;
    default: *min = INT_MIN, *max = INT_MAX; return 1;
    }
    return value >= *min && value <= *max;
}

static int abilityWordOf(int kind, long long id, char *out, size_t size) {
    const char *name = NULL;
    for (size_t i = 0; i < sizeof RECORD_WORDS / sizeof RECORD_WORDS[0] && !name; i++)
        if (RECORD_WORDS[i].record == kind && RECORD_WORDS[i].kind == WORD_ABILITY && RECORD_WORDS[i].value == (unsigned long long)id) name = RECORD_WORDS[i].word;
    if (!name && (kind == RECORD_MONSTER || kind == RECORD_ITEM || kind == RECORD_RITUAL)) name = ritualEffectWord((int)id);
    if (!name) return 0;
    snprintf(out, size, "%.*s", (int)strcspn(name, "/"), name);
    return 1;
}

static int isAbilityNumber(int kind, long long id, long long value, long long *min, long long *max) {
    char word[48];
    *min = INT_MIN, *max = INT_MAX;
    if (kind != RECORD_CLASS && kind != RECORD_TERRAIN && id > MONSTER_ABILITY_POWER_BASE && id <= G32(RVA_RITPOW_COUNT))
        return *min = 0, *max = CONTENT_LEVEL_LAST, value >= 0 && value <= CONTENT_LEVEL_LAST;
    if (!abilityWordOf(kind, id, word, sizeof word)) return 1;
    return contentNumberTakes(contentNumberRow(CONTENT_KIND_LETTERS[kind], word, 0), value, min, max);
}

static int isRitualStep(long long ritual, long long step) { return ritual + step >= 0 && ritual + step <= G32(RVA_RITUAL_COUNT); }

static int isRitualLevel(long long level, unsigned long long flags) {
    return level >= 0 && level <= (flags & (RITUAL_FLAG_FREE | RITUAL_FLAG_NOSTART) ? CONTENT_LEVEL_LAST : CONTENT_LEVEL_DRAWN);
}

static int isRitualLevelWrite(const unsigned char *record, long long level, unsigned long long flags) {
    return isRitualLevel(level, flags) || !isRitualLevel(*(const int *)(record + RITUAL_LEVEL), *(const unsigned long long *)(record + RITUAL_FLAGS));
}
