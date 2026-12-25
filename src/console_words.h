// ---- The console's .c5m words ------------------------------------------------------------------------
#pragma once

enum {
    CONSOLE_WORD_NONE,
    CONSOLE_WORD_SELECT,
    CONSOLE_WORD_EDIT,
    CONSOLE_WORD_NEXT_TURN,
    CONSOLE_WORD_NEXT_GAME,
    CONSOLE_WORD_ANYWHERE,
    CONSOLE_WORD_FILE,
    CONSOLE_WORD_MOD,
    CONSOLE_WORD_END,
    CONSOLE_WORD_EVENT,
    CONSOLE_WORD_INCLUDE,
    CONSOLE_WORD_IN_EVENT,
    CONSOLE_WORD_INFO,
    CONSOLE_WORD_SETTING,
    CONSOLE_WORD_NEW_SLOT,
    CONSOLE_WORD_LANGUAGE,
    CONSOLE_WORD_DATA_CAP,
    CONSOLE_WORD_NO_EFFECT,
};

enum {
    CONSOLE_KIND_GROUP = RECORD_RITUAL + 1,
    CONSOLE_KIND_RECORDS,
    CONSOLE_KIND_SPELL = CONSOLE_KIND_RECORDS,
    CONSOLE_KIND_PATH,
    CONSOLE_KIND_LOOK,
    CONSOLE_KIND_AFFLICTION,
    CONSOLE_KIND_NAMES,
    CONSOLE_KIND_POOL,
    CONSOLE_KIND_CORPSE,
    CONSOLE_KIND_GROUND,
    CONSOLE_KIND_PACK,
    CONSOLE_KIND_BATTLEMAP,
    CONSOLE_KIND_SCATTER,
    CONSOLE_KIND_FACTION,
    CONSOLE_KIND_EVENT,
    CONSOLE_KINDS,
    CONSOLE_KIND_PLANE = CONSOLE_KINDS,
    CONSOLE_KIND_PLAYER,
    CONSOLE_NAME_KINDS
};
static const char CONSOLE_KIND_LETTERS[] = "MWICTRGSPLANBKUQVXFE";
_Static_assert(sizeof CONSOLE_KIND_LETTERS - 1 == CONSOLE_KINDS, "one letter a kind");

typedef struct {
    unsigned char group;
    const char *kinds, *args, *words;
} ConsoleWords;

static const ConsoleWords CONSOLE_WORDS[] = {
    {CONSOLE_WORD_SELECT, "M", "s#?", "selectmonster newmonster"},
    {CONSOLE_WORD_SELECT, "W", "W", "selectweapon"},
    {CONSOLE_WORD_SELECT, "W", "s", "newweapon"},
    {CONSOLE_WORD_SELECT, "I", "s", "selectitem newitem"},
    {CONSOLE_WORD_SELECT, "C", "C", "selectclass"},
    {CONSOLE_WORD_SELECT, "C", "", "newclass"},
    {CONSOLE_WORD_SELECT, "T", "#", "selectterr"},
    {CONSOLE_WORD_SELECT, "R", "s#?", "selectritual newritual"},
    {CONSOLE_WORD_SELECT, "G", "#", "selectterrgroup"},
    {CONSOLE_WORD_SELECT, "S", "s", "newspell selectspell"},
    {CONSOLE_WORD_EDIT, "S", "s@", "matchspellpath"},
    {CONSOLE_WORD_SELECT, "P", "s", "newspellpath"},
    {CONSOLE_WORD_SELECT, "P", "P", "selectspellpath"},
    {CONSOLE_WORD_SELECT, "L", "s", "newvfx"},
    {CONSOLE_WORD_SELECT, "L", "@", "selectvfx"},
    {CONSOLE_WORD_EDIT, "LQ", "s@", "matchmod"},
    {CONSOLE_WORD_SELECT, "A", "s", "newaffliction selectaffliction"},
    {CONSOLE_WORD_SELECT, "N", "s", "newnametype selectnametype"},
    {CONSOLE_WORD_EDIT, "MIT", "s", "name"},
    {CONSOLE_WORD_EDIT, "MIR", "s", "descr"},
    {CONSOLE_WORD_EDIT, "MT", "", "clearspec"},
    {CONSOLE_WORD_EDIT, "I", "", "clearspec clearmove clearweapons"},
    {CONSOLE_WORD_EDIT, "M", "", "clearmove clearweapons"},
    {CONSOLE_WORD_EDIT, "M", "m", "copystats copyspr"},
    {CONSOLE_WORD_EDIT, "M", "##?", "power"},
    {CONSOLE_WORD_EDIT, "M", "i=", "startitem"},
    {CONSOLE_WORD_EDIT, "M", "#W!",
     "meleeweapon meleeweaponbonus meleeweaponspec meleeweaponlong meleeweapon50s rangedweapon rangedweaponbonus rangedweapon25 "
     "rangedweapon50 rangedweapon50s rangedweapon50x siegeweapon assassinweapon prebatweapon"},
    {CONSOLE_WORD_EDIT, "M", "P#!", "spellweapon spellweapon50 spellweapon50s spellweaponbonus spellweaponsingle"},
    {CONSOLE_WORD_EDIT, "MIR", "#", "poisonaura poisonspikes"},
    {CONSOLE_WORD_EDIT, "MIR", "x", "nametype pathboost"},
    {CONSOLE_WORD_EDIT, "R", "x", "newspell1 newspell2 newspell3"},
    {CONSOLE_WORD_EDIT, "MIR", "M",
     "spawnoffs growoffs lookslike landshape watershape elysiumshape celestialshape skyshape agarthashape infernoshape hadesshape "
     "aztlanshape primalshape elementalshape voidshape"},
    {CONSOLE_WORD_EDIT, "R", "L", "planereq noplanereq setplane planeloc planeswap aionlyplane"},
    {CONSOLE_WORD_EDIT, "R", "Y", "setplayer failplayer promplayer"},
    {CONSOLE_WORD_EDIT, "M", "Y", "wanderattack revertowner"},
    {CONSOLE_WORD_EDIT, "MI", "L", "homeplane"},
    {CONSOLE_WORD_EDIT, "MI", "L?", "reformplane banishplane"},
    {CONSOLE_WORD_EDIT, "MIR", "M~", "split"},
    {CONSOLE_WORD_EDIT, "MIR", "x~", "reanimate squareench enchherereq putcorpses"},
    {CONSOLE_WORD_EDIT, "MIR", "B~", "gainbless"},
    {CONSOLE_WORD_EDIT, "MI", "b?~", "holy"},
    {CONSOLE_WORD_EDIT, "MIR", "",
     "gatherherbs gatherfungus gathersacr gatherhands gatherweed gathergems gatheranygems seegems gatherrelics gatherlifeforce troll "
     "ainofollower stonebeing noeyes maptele autoastrology twistfate terrstealthinv holyvengeance greedy brigand pickupbrigands "
     "adventurer pickupadvent partyleader falselife nodrop allrit pathboost summoning reducetown destroyterr castertarg trollifyloc "
     "centerloc closewin nomonreq nomonhomereq sacrscale updatehome farsummon nomonmasteryreq nomonelysiumreq centercaster unfollowtarg "
     "simulacrum forgetrits movehome forgetcurrit ritequipall ainosimul nomonworldreq nomonplayerreq monworldreq monplayerreq"},
    {CONSOLE_WORD_EDIT, "MIR", "~", "raisedead raiseanimals"},
    {CONSOLE_WORD_EDIT, "W", "", "clearwspec next nextalways"},
    {CONSOLE_WORD_EDIT, "W", "W", "nextwep nextalwayswep"},
    {CONSOLE_WORD_EDIT, "W", "#", "sndvol reloadsnd"},
    {CONSOLE_WORD_EDIT, "W", "#", "look flylook"},
    {CONSOLE_WORD_EDIT, "W", "@", "vfx flyvfx"},
    {CONSOLE_WORD_EDIT, "W", "m?~", "reanimate mutate"},
    {CONSOLE_WORD_EDIT, "W", "@", "reanimatecorpse"},
    {CONSOLE_WORD_EDIT, "W", "m", "reanimateinto"},
    {CONSOLE_WORD_EDIT, "I", "i", "copystats copyspr"},
    {CONSOLE_WORD_EDIT, "I", "w", "itemwep"},
    {CONSOLE_WORD_EDIT, "I", "#q", "combatsum"},
    {CONSOLE_WORD_EDIT, "I", "#p", "combatspell"},
    {CONSOLE_WORD_EDIT, "I", "x", "makeaff makeben"},
    {CONSOLE_WORD_EDIT, "R", "", "clearritspec"},
    {CONSOLE_WORD_EDIT, "R", "r", "copyritual"},
    {CONSOLE_WORD_EDIT, "R", "q!", "addstring"},
    {CONSOLE_WORD_EDIT, "R", "#", "ritpow"},
    {CONSOLE_WORD_EDIT, "R", "##=", "cost"},
    {CONSOLE_WORD_EDIT, "R", "R#?", "gainrit"},
    {CONSOLE_WORD_ANYWHERE, "", "", "newritpow"},
    {CONSOLE_WORD_NEXT_TURN, "CT", "m#####!", "addunitrec addmercrec"},
    {CONSOLE_WORD_NEXT_TURN, "CT", "m####!", "addcomrec"},
    {CONSOLE_WORD_NEXT_TURN, "CT", "", "clearrec"},
    {CONSOLE_WORD_NEXT_TURN, "CT", "^", "humanrec nogathererrec towerrec"},
    {CONSOLE_WORD_NEXT_TURN, "CT", "^@", "templerec libraryrec atavirec terrainrec recname recvariant recnobase"},
    {CONSOLE_WORD_NEXT_TURN, "CT", "^#", "recterr priestrec"},
    {CONSOLE_WORD_NEXT_TURN, "CT", "^##", "recxcost"},
    {CONSOLE_WORD_NEXT_TURN, "CT", "^k@=", "reclimiter"},
    {CONSOLE_WORD_NEXT_TURN, "CT", "^m@", "recxunits recxcom"},
    {CONSOLE_WORD_NEXT_TURN, "C", "", "stdtroops nostdtroops"},
    {CONSOLE_WORD_NEXT_GAME, "C", "", "clearstartunits clearstartterr"},
    {CONSOLE_WORD_NEXT_GAME, "C", "m#!", "addstartunits"},
    {CONSOLE_WORD_NEXT_GAME, "C", "m!", "addstartcom"},
    {CONSOLE_WORD_NEXT_GAME, "C", "m", "setmaincom"},
    {CONSOLE_WORD_NEXT_GAME, "C", "#=", "addstartterr"},
    {CONSOLE_WORD_NEXT_GAME, "C", "#", "hometerr createcit likesnorth likessouth likescoast aiclass"},
    {CONSOLE_WORD_NEXT_GAME, "C", "L", "startplane"},
    {CONSOLE_WORD_EDIT, "C", "s", "setclassname classdescr classabdescr libbonusdescr townbonusdescr templebonusdescr"},
    {CONSOLE_WORD_EDIT, "T", "", "clearfort"},
    {CONSOLE_WORD_EDIT, "G", "s", "setname"},
    {CONSOLE_WORD_EDIT, "G", "#", "addterr remterr"},
    {CONSOLE_WORD_EDIT, "G", "", "addallforests addalljungles addallsettlements invert"},
    {CONSOLE_WORD_NEXT_GAME, "", "Y###", "playercolor"},
    {CONSOLE_WORD_NEXT_GAME, "", "s", "forcesociety"},
    {CONSOLE_WORD_ANYWHERE, "", "ss", "translation"},
    {CONSOLE_WORD_ANYWHERE, "", "#", "sampleismusic sampleisloopmusic"},
    {CONSOLE_WORD_FILE, "M", "f", "spr1 spr2"},
    {CONSOLE_WORD_FILE, "IT", "f", "spr"},
    {CONSOLE_WORD_FILE, "", "#f", "sample fontfile"},
    {CONSOLE_WORD_FILE, "", "f", "mapfile"},
    {CONSOLE_WORD_FILE, "", "f@", "fallbackfont"},
    {CONSOLE_WORD_FILE, "", "@", "fontlanguage"},
    {CONSOLE_WORD_INCLUDE, "", "f", "include"},
    {CONSOLE_WORD_EDIT, "M", "@",
     "keepweapons keepspellpaths startaff growkills growxp fixedname itemslots uniquegroup magictattoo transportland transportair"},
    {CONSOLE_WORD_EDIT, "MI", "@",
     "forest jungle small combatcaster hates hated tag killres polymorphres petrifyres feebleres rangebonus mirrorcloaking "
     "bringerofplenty limitgem wallcover wallrangebonus healarmy bypassnoheal disenchant"},
    {CONSOLE_WORD_EDIT, "MIR", "@", "disenchantname"},
    {CONSOLE_WORD_EDIT, "I", "@",
     "consumableitem extralife eyeitem heartitem indestructible itemgroup useableitem usebeanstalk usebreakseal useonlyin usepit "
     "useplanetravel usereveal useteleport newspell1 newspell2 newspell3 spellweapon spellweaponitem"},
    {CONSOLE_WORD_EDIT, "W", "@",
     "beamwidth beamlines chain chainall chainchance chainfriend chainreq chainfrom chainrange doesntaffect onlyaffects doubledmgvs minrange vfxcolor "
     "flyvfxcolor vfxsmokecolor flyvfxsmokecolor lookcolor flylookcolor"},
    {CONSOLE_WORD_EDIT, "WR", "@", "noexplode"},
    {CONSOLE_WORD_EDIT, "R", "@", "andterr castermaxcast disenchantable ornearby orterr resurrect ritualmenu randartifact tripleentityrejoin spellweapon"},
    {CONSOLE_WORD_EDIT, "S", "@",
     "spellpath path weapon slowcast notsea notunderground prioritylearn heallivingarmy healhumanarmy healarmy bypassnoheal clearspell level burnforest name descr"},
    {CONSOLE_WORD_EDIT, "P", "@", "name"},
    {CONSOLE_WORD_EDIT, "L", "@",
     "copyvfx vfxparticles vfxspeed vfxrise vfxduration vfxsize vfxcolor clearvfx vfxsmokeparticles "
     "vfxsmokespeed vfxsmokerise vfxsmokeduration vfxsmokesize vfxsmokecolor"},
    {CONSOLE_WORD_FILE, "L", "f", "spr vfxsmokespr"},
    {CONSOLE_WORD_EDIT, "A", "@",
     "addstring battleaff clearaffliction descr growtime killunit newunits message str morale mr rank hp armor"},
    {CONSOLE_WORD_EDIT, "N", "@", "addname clearnametype"},
    {CONSOLE_WORD_END, "", "", "end"},
    {CONSOLE_WORD_EVENT, "", "", "playerevent squareevent"},
    {CONSOLE_WORD_IN_EVENT, "E", "",
     "addstring endevent if or elseif else comname killsquare makeblind makediseased makeminoraff makenhwound makestationary namesquare newitem closeportal "
     "portalloc removeitem squareactivated squarename targetunitloc"},
    {CONSOLE_WORD_IN_EVENT, "E", "#", "alterterrain chance gainxp minturnnbr turnnbr"},
    {CONSOLE_WORD_IN_EVENT, "E", "#?",
     "aiplayer armyowner changeowner class cureoneaff hascom hascomhere hasitem hasitemhere hasunit hasunithere holdit humanplayer killunit "
     "makeaff makeben message minanimalcorpses mincorpses minhumancorpses minhumanoidcorpses newunits plane player promote putcorpses randitem "
     "randmisc removeanimalcorpses removecorpses removehumanoidcorpses scatterloc season seasonleft setting spellweapon squareowner terrain"},
    {CONSOLE_WORD_IN_EVENT, "E", "##",
     "addvar copyvar randloc setloc setvar varequal vargreater varlesser varvarequal varvargreater varvarlesser"},
    {CONSOLE_WORD_IN_EVENT, "E", "#?#?", "hasaffunithere minunitshere openportal ownsloc ownsloctarg promoteunits"},
    {CONSOLE_WORD_IN_EVENT, "E", "###", "addresources reveal"},
    {CONSOLE_WORD_IN_EVENT, "E", "#?#?#?", "minterrains minunits"},
    {CONSOLE_WORD_INFO, "", "",
     "icon description modversion coeversion modprio requires personalmod nomultiplayer needs_script_extender needs_coe5se "
     "needs_glu32.dll_and_CoE5SE_enabled_at_launch"},
    {CONSOLE_WORD_SETTING, "", "",
     "newsetting newsettingheader newsettingpage selectsetting selectsettingpage onoff choice key default fixed group label option optiontip parent restart tip"},
    {CONSOLE_WORD_NEW_SLOT, "", "",
     "newfaction newplane planesize planefill planelike planepopulate planeicon planefile planepiece planezone planezoneswap "
     "planezoneunits planezonepopulate planeunits"},
    {CONSOLE_WORD_LANGUAGE, "", "", "language languagename"},
    {CONSOLE_WORD_DATA_CAP, "", "", "maxdata"},
    {CONSOLE_WORD_NO_EFFECT, "", "", "expand_ritual_table"},
    {CONSOLE_WORD_SELECT, "B", "s", "newblesspool"},
    {CONSOLE_WORD_SELECT, "B", "b", "selectglobalblesspool selectblesspool"},
    {CONSOLE_WORD_EDIT, "B", "@", "addbless removebless clearblesspool icon"},
    {CONSOLE_WORD_EDIT, "B", "b", "copyblesspool"},
    {CONSOLE_WORD_EDIT, "B", "s", "blessname descr"},
    {CONSOLE_WORD_SELECT, "K", "s@", "newcorpsetype newcorpsekind selectcorpsetype"},
    {CONSOLE_WORD_EDIT, "K", "s@", "addcorpsetype"},
    {CONSOLE_WORD_EDIT, "K", "", "clearcorpsetype"},
    {CONSOLE_WORD_EDIT, "M", "@", "corpsetype corpsekind"},
    {CONSOLE_WORD_EDIT, "R", "@", "raisecorpses raiseinto needcorpses excludecorpses maxraise farraisedead farraiseanimals farraisecorpses"},
    {CONSOLE_WORD_EDIT, "C", "@", "nomercs clearclasshero"},
    {CONSOLE_WORD_EDIT, "C", "m", "classhero"},
    {CONSOLE_WORD_NEXT_GAME, "C", "m", "variantcom variantunit variantinto"},
    {CONSOLE_WORD_EDIT, "M", "@", "battlesize tripleentity tripleentityspellpath tripleentityterrain transportmap transportheart transportterrain"},
    {CONSOLE_WORD_EDIT, "M", "l@", "planeshape"},
    {CONSOLE_WORD_EDIT, "T", "@", "heartclaim wildspawn hotconvert fullforest"},
    {CONSOLE_WORD_EDIT, "R", "@", "randitemloc randnewitemloc randomequip itemgrouponly"},
    {CONSOLE_WORD_EDIT, "R", "@",
     "guildsquareench remsquareench incsquareench noenchherereq purgeguilds enchhide enchgold enchenemygold enchiron enchenemyiron "
     "enchtrade enchenemytrade enchlibrary enchsummon enchenemysummon enchitem enchgoldbonus enchironbonus enchtradebonus enchminebonus "
     "enchseabonus enchpirate enchadventurer enchbrigand enchmerc enchfort enchaff enchenemyaff"},
    {CONSOLE_WORD_ANYWHERE, "", "s", "disableevent"},
    {CONSOLE_WORD_SELECT, "U", "@", "terrainart terrainlooks"},
    {CONSOLE_WORD_EDIT, "U", "@", "terrainground terraindecor terrainsprite"},
    {CONSOLE_WORD_SELECT, "Q", "s", "newspritepack selectspritepack"},
    {CONSOLE_WORD_FILE, "QU", "f@", "spr"},
    {CONSOLE_WORD_EDIT, "T", "s@", "terrainscatter terraincenter"},
    {CONSOLE_WORD_EDIT, "T", "@", "terrainclearcenter"},
    {CONSOLE_WORD_SELECT, "V", "f", "battlemap"},
    {CONSOLE_WORD_EDIT, "V", "@", "battleterrain battlefort battlereplace battleweight battlewhen battleplane battlenoscatter battleground"},
    {CONSOLE_WORD_SELECT, "X", "@", "battlescatter"},
    {CONSOLE_WORD_EDIT, "X", "m@", "battleobject"},
    {CONSOLE_WORD_SELECT, "F", "a", "selectfaction"},
    {CONSOLE_WORD_EDIT, "F", "@",
     "clearfaction factionlike factionhome factionactive factionwander factionwandergate factiontithe factionworldevents factionconquest "
     "factionstatue factionspawnsite factionfuel factionspawn factionmonument factionmonumentrule factionmonumentevent factionplaneshift "
     "factionloyalty factiongather factiongateway factioncaravan factionhorrors factionavoid factionplane factionnews"},
    {CONSOLE_WORD_NEXT_GAME, "F", "@", "factionname factioncolor factionpopulate factionunits factionpopulateterrain"},
};
#define CONSOLE_WORDS_COUNT ((int)(sizeof CONSOLE_WORDS / sizeof CONSOLE_WORDS[0]))

static const char CONSOLE_PLAIN_WORDS[] =
    "onlyaffects doesntaffect doubledmgvs chainreq chainfrom beamwidth noexplode healarmy itemgroup itemgrouponly vfxcolor flyvfxcolor lookcolor flylookcolor "
    "vfxparticles vfxspeed vfxrise vfxduration vfxsize randartifact reanimate reanimatecorpse addbless removebless corpsekind corpsetype newcorpsekind newcorpsetype raisecorpses farraisecorpses "
    "farraisedead farraiseanimals raisedead raiseanimals putcorpses needcorpses excludecorpses mincorpses removecorpses randitemloc "
    "randnewitemloc terrainscatter planepiece planepopulate planezone planezonepopulate factionactive factionavoid factioncaravan "
    "factionconquest factiongateway factiongather factionhorrors factionloyalty factionmonument factionmonumentevent factionmonumentrule "
    "factionplaneshift factionpopulate factionspawn factionspawnsite factionstatue factiontithe factionwandergate factionworldevents "
    "newsetting newsettingpage selectsetting selectsettingpage parent key default requires";

static int consoleTakesPlainWords(const char *word) {
    char trait[WEAPON_TRAIT_WORD_SIZE];
    if (wordsHold(CONSOLE_PLAIN_WORDS, word) || healArmyWordTrait(word, strlen(word), trait, sizeof trait)) return 1;
    for (int i = 0; i < modCommandCount; i++)
        if (!strcmp(modCommands[i].name, word)) return 1;
    return 0;
}

static int consoleRecordWord(int kind, const char *word) {
    if (kind < 0 || kind > RECORD_RITUAL) return 0;
    if (recordWordRow(kind, word)) return 1;
    return (kind == RECORD_MONSTER || kind == RECORD_ITEM || kind == RECORD_RITUAL) && abilityIdOfWord(word) >= 0;
}

static int consoleRowTakesKind(const ConsoleWords *row, int kind) { return kind >= 0 && strchr(row->kinds, CONSOLE_KIND_LETTERS[kind]) != NULL; }

static const ConsoleWords *consoleWordsRow(const char *word, int kind) {
    const ConsoleWords *first = NULL;
    for (int i = 0; i < CONSOLE_WORDS_COUNT; i++) {
        const ConsoleWords *row = &CONSOLE_WORDS[i];
        if (!wordsHold(row->words, word)) continue;
        if (consoleRowTakesKind(row, kind)) return row;
        if (!first) first = row;
    }
    return first;
}

static int consoleWordTakesKind(const char *word, int kind) {
    char trait[WEAPON_TRAIT_WORD_SIZE];
    const ConsoleWords *row = consoleWordsRow(word, kind);
    if (row && (consoleRowTakesKind(row, kind) || !row->kinds[0])) return row->kinds[0] != 0;
    return consoleRecordWord(kind, word) || ((kind == RECORD_MONSTER || kind == RECORD_ITEM || kind == CONSOLE_KIND_SPELL) && healArmyWordTrait(word, strlen(word), trait, sizeof trait));
}

static char consoleNumberLetter(const char *word, int kind) {
    const ConsoleWords *row = consoleWordsRow(word, kind);
    return kind >= 0 && ((row && consoleRowTakesKind(row, kind)) || consoleRecordWord(kind, word)) ? CONSOLE_KIND_LETTERS[kind] : 0;
}

static int consoleWordRule(const char *word, int kind, const char **args, int *fits) {
    static const char *const KIND_ARGS[] = {[WORD_FIELD] = "#", [WORD_FLAG] = "", [WORD_ABILITY] = "#", [WORD_FLAG_CLEAR] = ""};
    char trait[WEAPON_TRAIT_WORD_SIZE];
    const ConsoleWords *row = consoleWordsRow(word, kind);
    *args = "", *fits = 0;
    if (row && (consoleRowTakesKind(row, kind) || !row->kinds[0])) {
        *args = row->args, *fits = 1;
        return row->group;
    }
    if (consoleRecordWord(kind, word)) {
        const RecordWord *record = recordWordRow(kind, word);
        *args = record ? KIND_ARGS[record->kind] : "#", *fits = 1;
        return CONSOLE_WORD_EDIT;
    }
    if (healArmyWordTrait(word, strlen(word), trait, sizeof trait)) {
        *fits = kind == RECORD_MONSTER || kind == RECORD_ITEM || kind == CONSOLE_KIND_SPELL;
        return CONSOLE_WORD_EDIT;
    }
    if (row && row->group != CONSOLE_WORD_IN_EVENT) return row->group;
    for (int k = 0; k <= RECORD_RITUAL; k++)
        if (consoleRecordWord(k, word)) return CONSOLE_WORD_EDIT;
    if (row) return row->group;
    for (int i = 0; i < modCommandCount; i++)
        if (!strcmp(modCommands[i].name, word)) {
            *fits = 1;
            return CONSOLE_WORD_MOD;
        }
    return CONSOLE_WORD_NONE;
}
