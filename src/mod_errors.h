#pragma once

#define MOD_ERROR_TEXT      160
#define MOD_ERROR_PIECE     60
#define MOD_ERROR_PATH      64
#define MOD_ERROR_ENTRIES   6
#define MOD_ERRORS_SHOWN    "mod_errors_shown.txt"
#define MOD_ERRORS_SHOWN_MAX 1000

typedef struct {
    char mod[MOD_NAME_MAX];
    char word[40];
    char file[MAX_PATH];
    char text[MOD_ERROR_TEXT];
    char source[160];
    int line, script;
    int found;
    int level;
    int order;
} ModError;

static ModError *lineErrors;
static int lineErrorCount, lineErrorCapacity;
static unsigned int modErrorVersion;

// ---- The line being read ------------------------------------------------------------------------------
static ReadLine readLineNow;
static struct {
    char mod[MOD_NAME_MAX];
    unsigned int file;
    int refused;
} readBlockNow;
static struct {
    char mod[MOD_NAME_MAX], word[40], aboveWord[40];
    unsigned int file;
    int isRefused, isAboveRefused;
} linesNow;
static int modPassLevel;

static int isBlockOpeningLine(const char *text) {
    return (!strncmp(text, "new", 3) && strncmp(text, "newunits", 8)) || !strncmp(text, "select", 6);
}

static void noteLineBegun(const char *text, const char *mod) {
    size_t length = strcspn(text, " \t\r\n");
    if (!length || *text == '#') return;
    int follows = linesNow.file == modFileNow() && !strcmp(linesNow.mod, mod);
    snprintf(linesNow.aboveWord, sizeof linesNow.aboveWord, "%s", follows ? linesNow.word : "");
    linesNow.isAboveRefused = follows && linesNow.isRefused, linesNow.isRefused = 0;
    snprintf(linesNow.word, sizeof linesNow.word, "%.*s", (int)length, text);
    snprintf(linesNow.mod, sizeof linesNow.mod, "%s", mod);
    linesNow.file = modFileNow();
}

static ReadLine beginReadLine(const char *text, const char *mod, int level) {
    ReadLine outer = readLineNow;
    if (!outer.text) noteLineBegun(text, mod);
    readLineNow = (ReadLine){text, mod, level};
    if (isBlockOpeningLine(text)) {
        readBlockNow.refused = 0, readBlockNow.file = modFileNow();
        snprintf(readBlockNow.mod, sizeof readBlockNow.mod, "%s", mod);
    }
    return outer;
}
static void endReadLine(ReadLine outer) { readLineNow = outer; }

// ---- What each refusal is told as ---------------------------------------------------------------------
typedef struct { const char *word, *reason, *text; } LineErrorText;
static const LineErrorText LINE_ERROR_TEXTS[] = {
    {"copyblesspool", "unknown_pool", "No blessing pool called '{q}'"},
    {"split", "unknown_monster", "No monster called '{name}'"},
    {"classhero", "unknown_terrain", "No terrain {terrain}"},
    {"factionlike", "unknown_preset", "No game faction called '{q}'"},
    {NULL, "unknown_pool", "No blessing pool called '{pool,name}'"},
    {NULL, "unknown_corpse_kind", "No corpse type called '{type,name}'"},
    {NULL, "unknown_name_list", "No name list called '{list}'"},
    {NULL, "unknown_path", "No magic path called '{q}'"},
    {NULL, "unknown_plane", "No plane called '{plane}'"},
    {NULL, "no_such_plane", "No plane called '{plane}'"},
    {NULL, "no_such_monster", "No monster called '{monster}'"},
    {NULL, "no_such_shape", "No monster called '{shape}'"},
    {NULL, "no_such_terrain", "No terrain called '{q}'"},
    {NULL, "unknown_effect", "No blessing called '{effect}'"},
    {NULL, "unknown_command", "No item command called '{q}'"},
    {NULL, "unknown_word", "Bad value for {word}[: {args}]"},
    {NULL, "unknown_vfx", "No vfx called '{q}'"},
    {NULL, "no_pack", "No sprite pack called '{q}'"},
    {NULL, "class_event", "'{q}' a class's event, not a random one"},
    {NULL, "faction_dropped", "Faction '{faction}' not in this game"},
    {"selectblesspool", "no_class", "selectblesspool only after newclass or selectclass; selectglobalblesspool for every class"},
    {NULL, "no_monster", "{word} only after newmonster or selectmonster"},
    {NULL, "no_monster_or_item", "{word} only after a monster or an item"},
    {NULL, "no_monster_item_or_ritual", "{word} only after a monster, an item or a ritual"},
    {NULL, "no_weapon", "{word} only after newweapon or selectweapon"},
    {NULL, "no_ritual", "{word} only after newritual or selectritual"},
    {NULL, "no_class", "{word} only after newclass or selectclass"},
    {NULL, "no_weapon_or_ritual", "{word} only after a weapon or a ritual"},
    {NULL, "no_terrain_block", "{word} only after selectterr"},
    {NULL, "no_affliction_block", "{word} only after newaffliction or selectaffliction"},
    {NULL, "no_vfx_block", "{word} only after newvfx or selectvfx"},
    {NULL, "no_copyvfx", "{word} only after copyvfx"},
    {NULL, "no_smoke", "No smoke in this vfx for {word}"},
    {NULL, "no_faction_block", "{word} only after newfaction or selectfaction"},
    {NULL, "no_plane_block", "{word} only after newplane"},
    {NULL, "no_zone", "{word} only after planezone"},
    {NULL, "no_spell_block", "{word} only after newspell or selectspell"},
    {NULL, "no_spell_path", "{word} only after newspellpath or selectspellpath"},
    {NULL, "no_name_list", "{word} only after newnametype or selectnametype"},
    {NULL, "no_bless_pool", "{word} only after a blessing pool"},
    {NULL, "no_corpse_type", "{word} only after selectcorpsetype"},
    {NULL, "no_looks_block", "{word} only after terrainart"},
    {NULL, "no_battlemap_block", "{word} only after battlemap"},
    {NULL, "no_battlescatter_block", "{word} only after battlescatter"},
    {NULL, "no_block", "{word} only after a spell, a monster or an item"},
    {NULL, "no_variant", "{word} only after variantcom"},
    {NULL, "no_record", "{word} only after a select line of the language block"},
    {NULL, "not_for_this_record", "{word} not a text of this record"},
    {NULL, "look_only", "Magic Tattoo takes blessname, icon and descr only, not {word}"},
    {NULL, "no_start", "{word} end with no start above it"},
    {"addstring", "no_newunits", "addstring only after newunits"},
    {NULL, "no_variantunit", "{word} only after variantunit"},
    {NULL, "no_language_block", "{word} only in a language block"},
    {NULL, "no_raisecorpses", "{word} only right after raisecorpses or farraisecorpses"},
    {NULL, "no_reanimatecorpse", "{word} only right after reanimatecorpse"},
    {NULL, "no_heal_line", "{word} only right after healarmy, heallivingarmy or healhumanarmy"},
    {NULL, "no_terrainscatter", "{word} only right after terrainscatter"},
    {NULL, "no_fallbackfont", "{word} only right after fallbackfont"},
    {NULL, "no_terrainground", "{word} only right after terrainground"},
    {NULL, "line_takes_no_plane", "The line above {word} takes no plane"},
    {NULL, "line_takes_no_news", "The line above {word} takes no news"},
    {NULL, "no_raiseinto", "{word} needs a raiseinto line under it"},
    {NULL, "no_reanimateinto", "{word} needs a reanimateinto line under it"},
    {NULL, "no_factionplane", "{word} needs a factionplane line under it"},
    {NULL, "no_variantinto", "{word} needs a variantinto line under it"},
    {NULL, "no_piece_above", "A cold, snow or snowcold line needs a line with no state word above it"},
    {NULL, "use_vfxsmokecolor", "Write vfxsmokecolor instead of {word} smoke"},
    {NULL, "use_flyvfxsmokecolor", "Write flyvfxsmokecolor instead of {word} smoke"},
    {NULL, "use_vfxsmokeparticles", "Write vfxsmokeparticles instead of {word} smoke"},
    {NULL, "use_vfxsmokespeed", "Write vfxsmokespeed instead of {word} smoke"},
    {NULL, "use_vfxsmokerise", "Write vfxsmokerise instead of {word} smoke"},
    {NULL, "use_vfxsmokeduration", "Write vfxsmokeduration instead of {word} smoke"},
    {NULL, "use_vfxsmokesize", "Write vfxsmokesize instead of {word} smoke"},
    {NULL, "use_vfxsmokespr", "Write vfxsmokespr instead of {word} smoke"},
    {NULL, "several_vfx", "Several mods have a vfx called '{q}', write on the next line: matchmod \"<mod>\""},
    {NULL, "several_packs", "Several mods have a sprite pack called '{q}', write on the next line: matchmod \"<mod>\""},
    {NULL, "match_not_first", "{word} only right after its select line"},
    {NULL, "second_match", "{word} twice in one block"},
    {NULL, "no_select", "{word} only after a select line"},
    {NULL, "wrong_match", "selectspell takes matchspellpath, not {word}"},
    {"matchmod", "unknown_vfx", "No vfx called '{name}' in mod '{q}'"},
    {"matchmod", "bad_value", "{word} needs a mod's name in quotes"},
    {"split", "bad_value", "{word} takes one monster's name a line"},
    {"andterr", "several_terrains", "Write one {word} line per terrain, or orterr for an alternative"},
    {"addcorpsetype", "bad_kind", "{word} takes one corpse type a line, in quotes"},
    {"orterr", "bad_value", "Bad value for {word}[: {value}]"}, {"orterr", "bad_terrain", "Bad value for {word}: {value} ({range})"},
    {"andterr", "bad_value", "Bad value for {word}[: {value}]"}, {"andterr", "bad_terrain", "Bad value for {word}: {value} ({range})"},
    {"ornearby", "bad_value", "Bad value for {word}[: {value}]"}, {"ornearby", "bad_terrain", "Bad value for {word}: {value} ({range})"},
    {"clearaffliction", "bad_value", "{word} takes nothing after it"},
    {"clearblesspool", "bad_value", "{word} takes nothing after it"},
    {"clearclasshero", "bad_value", "{word} takes nothing after it"},
    {"clearcorpsetype", "bad_value", "{word} takes nothing after it"},
    {"clearfaction", "bad_value", "{word} takes nothing after it"},
    {"clearnametype", "bad_value", "{word} takes nothing after it"},
    {"clearspell", "bad_value", "{word} takes nothing after it"},
    {"clearvfx", "bad_value", "{word} takes nothing after it"},
    {"itemgrouponly", "bad_value", "{word} takes nothing after it"},
    {"battleaff", "bad_value", "{word} takes nothing after it"},
    {"recxunits", "no_name", "{word} needs a recname under it"},
    {"recxcom", "no_name", "{word} needs a recname under it"},
    {"recnobase", "no_units", "{word} needs recxunits or recxcom[ in {variant}]"},
    {"fallbackfont", "no_font_file", "{word} needs a font file in quotes"},
    {NULL, "no_name", "{word} needs a name in quotes"},
    {NULL, "no_record_name", "{word} needs a name in quotes"},
    {NULL, "no_monster_name", "{word} needs a monster's name in quotes"},
    {NULL, "no_mod_name", "{word} needs a mod's name"},
    {NULL, "no_version", "{word} needs a version"},
    {NULL, "no_plane", "{word} needs a plane's name in quotes"},
    {NULL, "no_shape", "{word} needs a monster's name in quotes"},
    {"newcorpsetype", "no_vanilla_kind", "{word} needs a vanilla corpse type, bypassvanillacorpse, or addcorpsetype lines under it"},
    {NULL, "no_vanilla_kind", "{word} needs a vanilla corpse type or bypassvanillacorpse"},
    {NULL, "no_trait", "{word} needs a trait"},
    {NULL, "no_command", "{word} needs an item's name, a tag or an item command"},
    {NULL, "no_text", "{word} needs text in quotes"},
    {NULL, "no_language_tag", "{word} needs a language tag in quotes"},
    {NULL, "no_chance", "{word} needs a chance"},
    {NULL, "no_path", "{word} needs a magic path"},
    {NULL, "no_group", "{word} needs a group's name in quotes"},
    {NULL, "group_too_long", "Group name too long for {word}"},
    {NULL, "no_pick_lines", "{word} needs addstring lines that start with |"},
    {NULL, "pick_lines_not_first", "{word} needs its | lines before the other addstring lines"},
    {NULL, "no_ground", "A ground picture needs a game terrain on terrainground"},
    {NULL, "no_decor", "terrainsprite needs a terraindecor line"},
    {NULL, "no_looks", "{word} needs a terrainground or a terraindecor line"},
    {NULL, "no_file", "{word} needs a .coem file in quotes"},
    {NULL, "no_place", "{word} needs a battleterrain or a battlefort line"},
    {NULL, "replace_without_fort", "battlereplace needs a battlefort line"},
    {NULL, "heart_without_battlemap", "{word} needs the vehicle's battle map"},
    {NULL, "heart_not_on_deck", "No {word} monster on the vehicle's battle map"},
    {NULL, "no_amount", "{word} {effect} needs an amount and a cap"},
    {NULL, "no_number", "{word} needs a number"},
    {NULL, "no_dice", "No dice for {word} in the text"},
    {NULL, "no_string", "{word} only after an addstring line"},
    {NULL, "no_level", "{word} needs a level"},
    {NULL, "missing_value", "{word} needs a value"},
    {"itemgrouponly", "no_effect", "{word} needs a {needs} line above it"},
    {NULL, "no_effect", "{word} needs a blessing"},
    {NULL, "no_terrain_line", "{word} needs a {needs} line above it"},
    {NULL, "no_nearby_line", "{word} needs a nearby or nonearby line above it"},
    {NULL, "terrain_anywhere", "{word} needs a terrain on the {needs} line above it"},
    {NULL, "takes_no_amount", "{word} {effect} takes a chance alone"},
    {NULL, "cap_too_high", "Cap too high for {word} {effect}[, {cap_max} at most]"},
    {NULL, "name_too_long", "Name too long for {word}[, {max} characters at most]"},
    {NULL, "too_long", "Name too long for {word}[, {max} characters at most]"},
    {NULL, "text_too_long", "Text too long for {word}[, {max} characters at most]"},
    {NULL, "line_too_long", "{word} line too long"},
    {NULL, "version_too_long", "Version too long for {word}"},
    {NULL, "text_draws_nothing", "{word} text with nothing to draw"},
    {NULL, "extra_text", "{word} takes nothing after it"},
    {NULL, "text_after_word", "{word} takes nothing after it"},
    {NULL, "trailing_text", "Extra text after {word}"},
    {NULL, "text_after_name", "{word} takes nothing after the name"},
    {NULL, "text_after_path", "{word} takes nothing after the path"},
    {NULL, "text_after_language", "{word} takes nothing after the name"},
    {NULL, "text_after_languagename", "{word} takes nothing after the name"},
    {NULL, "text_after_fontlanguage", "{word} takes nothing after the language tag"},
    {NULL, "text_after_fallbackfont", "{word} takes nothing after the file and the language tag"},
    {NULL, "not_a_number", "{word} needs a number"},
    {NULL, "out_of_range", "Value out of range for {word}[: {args}][ ({range})]"},
    {NULL, "bad_radius", "Bad radius for {word}[: {args}][ ({range})]"},
    {NULL, "index_out_of_range", "No option {index} in setting '{name}'"},
    {NULL, "number_not_first", "{word} needs its number first"},
    {NULL, "zero_count", "A count of 0 only on a cold, snow or snowcold line"},
    {NULL, "unexpected_value", "Bad value for {word}: {value}"},
    {NULL, "bad_kind", "No corpse type in {word}[: {args}]"},
    {NULL, "not_one_kind", "{word} takes one corpse type, not a group"},
    {NULL, "not_a_group", "Corpse type '{name}' not a group"},
    {NULL, "vanilla_kind", "{word} takes a mod's corpse type, not a vanilla one"},
    {NULL, "custom_kind", "{word} takes a vanilla corpse type only"},
    {NULL, "not_humanoid", "{word} takes a humanoid corpse type only"},
    {NULL, "not_animal", "{word} takes an animal corpse type only"},
    {NULL, "no_corpse_type_here", "{word} takes no corpse type"},
    {NULL, "name_taken", "Name '{name}' taken already[ by mod '{cause}']"},
    {NULL, "name_clash", "Enchantment '{name}' too like '{taken_by}'"},
    {NULL, "game_pool", "'{name}' a game blessing pool: selectglobalblesspool \"{name}\""},
    {NULL, "same_pool", "{word} takes another pool's name"},
    {NULL, "not_in_pool", "No {effect} in blessing pool '{pool}'"},
    {NULL, "left_out", "{effect} not a blessing CoE5SE gives"},
    {NULL, "vanilla_faction", "{word} takes a mod's faction, not the game's '{q}'"},
    {NULL, "script_faction", "{word} takes no faction from a script: '{q}'"},
    {NULL, "game_plane", "{word}: '{home,plane}' a game plane"},
    {NULL, "terrain_needs_owncitadel", "{word} with a terrain only at factionspawnsite owncitadel"},
    {NULL, "no_spawn_site", "{word} with factionspawnsite none never spawns"},
    {NULL, "owncitadel_needs_home", "{word} at owncitadel needs a factionhome"},
    {NULL, "never_active", "{word} with factionactive never never spawns"},
    {NULL, "no_monument", "{word} at the monument needs a factionmonument"},
    {NULL, "already_set", "{word} set already, first line kept"},
    {NULL, "duplicate_line", "{word} set already, first line kept"},
    {NULL, "duplicate_fallbackfont", "Font '{file}' listed already"},
    {NULL, "already_started", "{word} start with one open since line {start}"},
    {NULL, "same_monster", "{word} takes another monster"},
    {NULL, "same_ritual", "{word} takes another ritual"},
    {NULL, "split_loop", "split to '{name}' leads back to '{monster}'"},
    {NULL, "past_last_monster", "{word} {value} on '{monster}' leads past the last monster"},
    {NULL, "terrain_list", "{word} not in a terrain's recruits"},
    {NULL, "no_gem_location", "{word} only after an offer at a gem location"},
    {NULL, "no_growtime", "Affliction '{name}': {word} never acts without growtime"},
    {NULL, "dmgtype_changed", "{word} replaced by a later dmgtype on '{name}'"},
    {NULL, "map_word_left_out", "Map word {word:map} not for a plane's file"},
    {NULL, "file_size_differs", "planesize not the size of the plane's file"},
    {NULL, "no_size", "Plane '{name}' needs a planesize"},
    {NULL, "no_fill", "Plane '{name}' needs a planefill, planelike or planefile"},
    {NULL, "no_recipe", "No planelike for {like}"},
    {NULL, "zone_has_units", "planezonepopulate off with planezoneunits in the same zone"},
    {NULL, "zone_populate_off", "planezoneunits with planezonepopulate off in the same zone"},
    {NULL, "no_piece", "No planepiece with the planezone's file"},
    {NULL, "no_such_piece", "No planepiece with the planezone's file"},
    {NULL, "not_a_mod_terrain", "{word} takes a mod's terrain, not the game's"},
    {NULL, "not_a_game_terrain", "{word} takes a game terrain, not a mod's"},
    {NULL, "no_way_in", "No planepiece square an army can enter"},
    {NULL, "outside_plane", "{word} outside the plane"},
    {NULL, "off_plane", "{word} outside the plane"},
    {NULL, "piece_too_large", "Set piece larger than the plane"},
    {NULL, "scatter_taken", "battlescatter of this terrain set by an earlier line"},
    {NULL, "fixed_path", "No {word} change for the game's own spell '{name}'"},
    {NULL, "game_ship", "{word}: '{monster}' a ship with the game's own deck"},
    {NULL, "no_deck_objects", "{word}: a battle map with nothing on it"},
    {NULL, "deck_too_tall", "{word}: a battle map too tall for a deck"},
    {NULL, "conditions_never_met", "{word} conditions never met"},
    {NULL, "no_other_class", "No class left without aiclass 2: '{class}' put back"},
    {NULL, "no_other_class_for_humans", "No class left for human players without aiclass 2: '{class}' put back"},
    {NULL, "no_other_class_for_ais", "No class left for AI players without aiclass 2: '{class}' put back"},
    {NULL, "no_other_class_for_slot", "No other class left for a random player: '{class}' used"},
    {NULL, "class_abilities_full", "Too many abilities on class '{class}' for {word}"},
    {NULL, "outside_event", "{word} only in an event"},
    {NULL, "after_else", "{word} after else"},
    {NULL, "if_after_branch", "if after elseif or else"},
    {NULL, "second_if", "A second if in one event"},
    {NULL, "or_after_actions", "or after an action"},
    {NULL, "not_in_squareevent", "{word} only in a playerevent"},
    {NULL, "not_in_event", "{word} with an affliction's name not in an event"},
    {NULL, "not_in_ritual", "{word} with an affliction's name not in a ritual"},
    {NULL, "maxdata_in_c5m", "{word} goes in the .c5se or on a #!@ line"},
    {NULL, "fallbackfont_in_c5m", "{word} goes in the .c5se or on a #!@ line"},
    {NULL, "personalmod_in_c5m", "{word} goes in the .c5se or on a #!@ line"},
    {NULL, "nomultiplayer_in_c5m", "{word} goes in the .c5se or on a #!@ line"},
    {NULL, "include_not_here", "{word} goes in the .c5se or on a #!@ line"},
    {NULL, "language_not_here", "{word} goes in the .c5se or on a #!@ line"},
    {NULL, "not_display_line", "{word} not in a language block"},
    {NULL, "personalmod_with_content", "personalmod in a mod with content"},
    {NULL, "personalmod_with_nomultiplayer", "personalmod and nomultiplayer in one mod"},
    {NULL, "no_description", "{word} for a mod with no description"},
    {NULL, "not_in_a_mod", "{word} only in a mod's file"},
    {NULL, "unknown_setting", "No setting called '{name}'"},
    {NULL, "bad_file", "Bad file name '{file,q}'"},
    {NULL, "bad_font_file", "Bad font file '{file,q}'"},
    {NULL, "bad_icon", "Bad picture: {args}"},
    {NULL, "bad_picture", "Not a .tga or .png picture: '{q}'"},
    {NULL, "not_a_tga", "Not a .tga picture: '{q}'"},
    {NULL, "not_a_battle_map", "Not a battle map: '{file,q}'"},
    {NULL, "file_not_found", "No file '{file,q}'"},
    {NULL, "font_file_not_found", "No file '{file,q}'"},
    {NULL, "icon_not_found", "No picture '{q}'"},
    {NULL, "folder_not_found", "No folder '{q}'"},
    {NULL, "empty_folder", "No .tga or .png pictures in '{q}'"},
    {NULL, "no_pictures", "Sprite pack '{q}' has no pictures"},
    {NULL, "file_wrong_case", "File '{file,q}' has wrong lower/UPPER case"},
    {NULL, "font_file_wrong_case", "File '{file,q}' has wrong lower/UPPER case"},
    {NULL, "icon_wrong_case", "File '{q}' has wrong lower/UPPER case"},
    {NULL, "folder_wrong_case", "Directory '{q}' has wrong lower/UPPER case"},
    {NULL, "file_link", "File '{file,q}' a link, not a file"},
    {NULL, "font_file_link", "File '{file,q}' a link, not a file"},
    {NULL, "icon_link", "File '{q}' a link, not a file"},
    {NULL, "folder_link", "Folder '{q}' a link, not a folder"},
    {NULL, "no_mapsize", "No mapsize in '{q}'"},
    {NULL, "picture_too_large", "Picture too large: '{q}'"},
    {NULL, "picture_not_loaded", "Picture not read: '{q}'"},
    {NULL, "not_decoded", "Picture not read: '{q}'"},
    {NULL, "cut_short", "Picture cut short: '{q}'"},
    {NULL, "size_not_power_of_two", "Picture sides not a power of two (64, 128, 256): '{q}'"},
    {NULL, "path_too_long", "Path too long: '{q}'"},
    {NULL, "include_path_too_long", "Path too long: '{file}'"},
    {NULL, "sidecar_path_too_long", "Path too long for the mod's .c5se"},
    {NULL, "duplicate_include", "File '{include}' included already"},
    {NULL, "own_file", "File '{include}' the mod's own, read already"},
    {NULL, "include_in_event", "include inside an event"},
    {NULL, "too_many", "Too many {word} lines"},
    {NULL, "list_full", "Too many terrain recruits[, {max} at most]"},
    {NULL, "too_many_kinds", "Too many corpse types[, {max} at most]"},
    {NULL, "too_many_pools", "Too many blessing pools[, {max} at most]"},
    {NULL, "too_many_abilities", "Too many abilities on '{monster,item}'[, {max} at most]"},
    {NULL, "too_many_effects", "Too many effects in one ritual[, {max} at most]"},
    {NULL, "too_many_heroes", "Too many heroes for one class[, {max} at most]"},
    {NULL, "too_many_splits", "Too many split names on '{monster}'"},
    {NULL, "too_many_lines", "Too many {word} lines[, {max,lines_max} at most]"},
    {NULL, "too_many_options", "Too many options for {word}[, the first {max} used]"},
    {NULL, "too_many_positions", "Too many item slots on '{monster}'[, {max} at most]"},
    {NULL, "too_many_particles", "Too many particles in one vfx"},
    {NULL, "no_free_path", "No free magic path for '{name}'"},
    {NULL, "no_free_slot", "No free spell slot for '{q}'"},
    {NULL, "no_room", "No room left for {word}"},
    {NULL, "pictures_full", "No room left for {word}"},
    {NULL, "out_of_memory", "Out of memory for {word}"},
    {NULL, "site_unavailable", "{word} not available on this game version"},
    {NULL, "hooks_failed", "{word} not available on this game version"},
    {NULL, "hook_not_installed", "{word} not available on this game version"},
    {NULL, "hooks_not_installed", "{word} not available on this game version"},
    {NULL, "searches_not_installed", "{word} not available on this game version"},
    {NULL, "gate_not_installed", "{word} not available on this game version"},
    {NULL, "not_installed", "{word} not available on this game version"},
    {NULL, "not_available", "{word} not available on this game version"},
    {NULL, "list_unexpected", "{word} not available on this game version"},
    {NULL, "table_unexpected", "{word} not available on this game version"},
    {NULL, "table_not_writable", "{word} not available on this game version"},
    {NULL, "table_not_moved", "{word} not available on this game version"},
    {NULL, "plane_table_not_moved", "{word} not available on this game version"},
    {NULL, "paths_not_expanded", "{word} not available on this game version"},
    {NULL, "faction_slots_not_ready", "{word} not available on this game version"},
    {NULL, "code_unwritable", "{word} not available on this game version"},
    {NULL, "out_of_monster_slots", ""}, {NULL, "out_of_weapon_slots", ""}, {NULL, "out_of_item_slots", ""}, {NULL, "out_of_class_slots", ""},
    {NULL, "out_of_ritual_slots", ""}, {NULL, "setting_rejected", ""},
};
#define NEXT_LINE_REASON "use_"

typedef struct {
    const char *word, *reason, *details, *args;
} LineRefusal;

static int isLogField(const char *at) {
    size_t n = strspn(at, "abcdefghijklmnopqrstuvwxyz_0123456789");
    return n && at[n] == '=';
}

static int readRefusalField(const LineRefusal *r, const char *key, size_t n, char *out, size_t size) {
    for (const char *at = r->details; at && *at; at = strchr(at, ' ') ? strchr(at, ' ') + 1 : NULL) {
        if (strncmp(at, key, n) || at[n] != '=') continue;
        const char *value = at + n + 1, *end = value;
        while (*end && !(*end == ' ' && isLogField(end + 1))) end++;
        while (end > value && isspace((unsigned char)end[-1])) end--;
        snprintf(out, size, "%.*s", (int)(end - value), value);
        return out[0] && strcmp(out, "-");
    }
    return 0;
}

static void readRefusalArgs(const LineRefusal *r, char *out, size_t size) {
    if (r->args) snprintf(out, size, "%s", r->args + strspn(r->args, " \t"));
    else if (!readRefusalField(r, "text", 4, out, size)) out[0] = '\0';
    size_t n = strcspn(out, "\r\n");
    while (n && isspace((unsigned char)out[n - 1])) n--;
    out[n] = '\0';
}

static int readRefusalQuoted(const char *args, int nth, char *out, size_t size) {
    const char *open = strchr(args, '"'), *end = NULL;
    for (int i = 0; open; i++) {
        end = strchr(open + 1, '"');
        size_t n = end ? (size_t)(end - open - 1) : strlen(open + 1);
        if (i == nth) {
            snprintf(out, size, "%.*s", (int)n, open + 1);
            return out[0] != '\0';
        }
        open = end ? strchr(end + 1, '"') : NULL;
    }
    snprintf(out, size, "%.*s", nth ? 0 : (int)strcspn(args, " \t"), args);
    return out[0] != '\0';
}

static int readRefusalPiece(const LineRefusal *r, const char *name, size_t n, char *out, size_t size) {
    char args[512];
    readRefusalArgs(r, args, sizeof args);
    if (n == 4 && !strncmp(name, "word", n)) return snprintf(out, size, "%s", r->word) > 0;
    if (n == 8 && !strncmp(name, "word:map", n)) return readRefusalField(r, "word", 4, out, size);
    if (n == 4 && !strncmp(name, "args", n)) return snprintf(out, size, "%s", args) > 0;
    if (n == 1 && *name == 'q') return readRefusalQuoted(args, 0, out, size);
    if (n == 2 && !strncmp(name, "q2", n)) return readRefusalQuoted(args, 1, out, size);
    if (n == 5 && !strncmp(name, "range", n)) {
        char min[32], max[32];
        int least = readRefusalField(r, "min", 3, min, sizeof min), most = readRefusalField(r, "max", 3, max, sizeof max);
        if (least && most) snprintf(out, size, "%s to %s", min, max);
        else if (most) snprintf(out, size, "%s at most", max);
        return most;
    }
    while (n) {
        size_t one = 0;
        while (one < n && name[one] != ',') one++;
        if (one == 1 && *name == 'q' ? readRefusalQuoted(args, 0, out, size) : readRefusalField(r, name, one, out, size)) return 1;
        n -= one < n ? one + 1 : one, name += one < n ? one + 1 : one;
    }
    return 0;
}

static int writeRefusalSentence(const LineRefusal *r, const char *format, char *out, size_t size) {
    size_t n = 0, optionalFrom = 0;
    int optional = 0, complete = 1, whole = 1;
    out[0] = '\0';
    for (const char *f = format; *f; f++) {
        char piece[256];
        const char *end = *f == '{' ? strchr(f, '}') : NULL;
        if (*f == '[') optional = 1, optionalFrom = n, complete = 1;
        else if (*f == ']') {
            if (!complete) out[n = optionalFrom] = '\0';
            optional = 0;
        } else if (end) {
            int has = readRefusalPiece(r, f + 1, (size_t)(end - f - 1), piece, sizeof piece);
            if (!has && !optional) has = readRefusalPiece(r, "q", 1, piece, sizeof piece);
            if (!has && optional) complete = 0;
            else if (!has) whole = 0;
            if (has && textCutLength(piece, MOD_ERROR_PIECE) < strlen(piece)) strcpy(piece + textCutLength(piece, MOD_ERROR_PIECE - 3), "...");
            if (has) appendText(out, size, &n, "%s", piece);
            f = end;
        } else appendText(out, size, &n, "%c", *f);
    }
    endAtWholeLetter(out, size);
    return whole;
}

static void lineErrorText(const LineRefusal *r, char *out, size_t size) {
    size_t prefix = sizeof NEXT_LINE_REASON - 1;
    for (int pass = 0; pass < 2; pass++)
        for (size_t i = 0; i < sizeof LINE_ERROR_TEXTS / sizeof LINE_ERROR_TEXTS[0]; i++) {
            const LineErrorText *t = &LINE_ERROR_TEXTS[i];
            if (strcmp(t->reason, r->reason) || (pass ? t->word != NULL : !t->word || strcmp(t->word, r->word))) continue;
            if (!t->text[0] || writeRefusalSentence(r, t->text, out, size)) {
                if (!t->text[0]) out[0] = '\0';
                return;
            }
        }
    char format[128], thing[48];
    int isUnknown = !strncmp(r->reason, "unknown_", 8), isTooMany = !strncmp(r->reason, "too_many_", 9);
    snprintf(thing, sizeof thing, "%s", r->reason + (isTooMany ? 9 : isUnknown ? 8 : 0));
    for (char *c = thing; *c; c++)
        if (*c == '_') *c = ' ';
    if (!strncmp(r->reason, NEXT_LINE_REASON, prefix)) snprintf(format, sizeof format, "Write on the next line: %s \"{q2}\"", r->reason + prefix);
    else if (isUnknown) snprintf(format, sizeof format, "No %s called '{%s}'", thing, r->reason + 8);
    else if (isTooMany) snprintf(format, sizeof format, "Too many %s[, {max} at most]", thing);
    else if (!strncmp(r->reason, "bad_", 4)) snprintf(format, sizeof format, "Bad value for {word}[: {args}][ ({range})]");
    else format[0] = '\0';
    if (!format[0] || !writeRefusalSentence(r, format, out, size)) writeRefusalSentence(r, "mod command '{word}' did nothing", out, size);
}

// ---- What another box or the log alone has ------------------------------------------------------------------------------
static const char *const LOG_ONLY_REASONS[] = {
    "no_such_record", "no_description",
    "no_other_class", "no_other_class_for_humans", "no_other_class_for_ais", "no_other_class_for_slot", "class_abilities_full",
    "faction_dropped", "dmgtype_changed", "name_clash",
    "no_free_path", "no_free_slot",
    "out_of_memory",
    "site_unavailable", "hooks_failed", "hook_not_installed", "hooks_not_installed", "searches_not_installed", "gate_not_installed",
    "not_installed", "not_available", "list_unexpected", "table_unexpected", "table_not_writable", "table_not_moved",
    "plane_table_not_moved", "paths_not_expanded", "faction_slots_not_ready", "code_unwritable",
};
static int isLogOnlyReason(const char *reason) {
    for (size_t i = 0; i < sizeof LOG_ONLY_REASONS / sizeof LOG_ONLY_REASONS[0]; i++)
        if (!strcmp(LOG_ONLY_REASONS[i], reason)) return 1;
    return 0;
}

static const char *const TOLD_WITH_CAUSE[] = {"name_taken", "too_many_lines", "too_many_splits"};
static int isToldWithCause(const char *reason) {
    for (size_t i = 0; i < sizeof TOLD_WITH_CAUSE / sizeof TOLD_WITH_CAUSE[0]; i++)
        if (!strcmp(TOLD_WITH_CAUSE[i], reason)) return 1;
    return 0;
}

static const struct { const char *reason, *words; int isShared, list; } FULL_LIST_REASONS[] = {
    {"too_many_kinds", NULL, 0, FULL_CORPSE_TYPES}, {"too_many_pools", NULL, 0, FULL_BLESSING_POOLS}, {"too_many_afflictions", NULL, 0, FULL_AFFLICTIONS},
    {"too_many_factions", NULL, 0, FULL_FACTIONS}, {"too_many_planes", " newplane ", 0, FULL_PLANES}, {"too_many_languages", NULL, 0, FULL_LANGUAGES},
    {"too_many_fallback_fonts", NULL, 0, FULL_FALLBACK_FONTS}, {"pictures_full", NULL, 0, FULL_PICTURES}, {"too_many_pictures", NULL, 1, FULL_PICTURES},
    {"list_full", NULL, 0, FULL_TERRAIN_RECRUITS}, {"too_many_paths", NULL, 1, FULL_TAUGHT_PATHS}, {"too_many", NULL, 1, FULL_TRANSPORTS},
    {"too_many_lines", " addbless removebless clearblesspool copyblesspool gainbless holy ", 1, FULL_BLESSING_LINES},
    {"too_many_lines", " randitemloc randnewitemloc ", 1, FULL_ITEM_LOCATIONS},
};
static int fullListOf(const char *word, const char *reason, const char *cause) {
    char asked[48];
    snprintf(asked, sizeof asked, " %s ", word);
    for (size_t i = 0; i < sizeof FULL_LIST_REASONS / sizeof FULL_LIST_REASONS[0]; i++)
        if (!strcmp(FULL_LIST_REASONS[i].reason, reason) && (!FULL_LIST_REASONS[i].words || strstr(FULL_LIST_REASONS[i].words, asked)) &&
            (!FULL_LIST_REASONS[i].isShared || !strcmp(cause, CAUSE_ALL_MODS)))
            return FULL_LIST_REASONS[i].list;
    return -1;
}

static const struct { const char *full, *after; } FULL_TABLE_REASONS[] = {
    {"out_of_monster_slots", "unknown_monster"}, {"out_of_monster_slots", "no_such_monster"}, {"out_of_monster_slots", "no_such_shape"},
    {"out_of_monster_slots", "unknown_heart"}, {"out_of_monster_slots", "past_last_monster"}, {"out_of_weapon_slots", "unknown_weapon"},
    {"out_of_item_slots", "unknown_item"}, {"out_of_class_slots", "unknown_class"}, {"out_of_ritual_slots", "unknown_ritual"},
    {"no_free_slot", "unknown_spell"}, {"no_free_path", "unknown_path"}, {"too_many_kinds", "unknown_corpse_kind"},
    {"too_many_pools", "unknown_pool"}, {"too_many_afflictions", "unknown_affliction"}, {"too_many_factions", "unknown_faction"},
    {"too_many_planes", "unknown_plane"}, {"too_many_planes", "no_such_plane"},
};
static unsigned int fullTablesNow;
static int isAfterFullTable(const char *reason) {
    for (size_t i = 0; i < sizeof FULL_TABLE_REASONS / sizeof FULL_TABLE_REASONS[0]; i++)
        if (fullTablesNow >> i & 1 && !strcmp(FULL_TABLE_REASONS[i].after, reason)) return 1;
    return 0;
}

static struct { int logOnly, line; char mod[MOD_NAME_MAX]; } latestRefusal;
static int isRefusalLogOnly(const char *mod, int line) {
    return latestRefusal.logOnly && latestRefusal.line == line && !strcmp(latestRefusal.mod, mod);
}

static int modMissesRequirement(const char *mod) {
    for (int i = 0; i < orderIssueCount; i++)
        if (orderIssues[i].kind != MOD_REQUIREMENT_CYCLE && !_stricmp(orderedMods[orderIssues[i].mod].name, mod)) return 1;
    return 0;
}

static int isUnknownNameText(const char *text) { return !strncmp(text, "No ", 3) && strstr(text, " called ") != NULL; }

static const struct { const char *reason, *first; } SECOND_LINE_REASONS[] = {
    {"no_raisecorpses", " raisecorpses farraisecorpses "}, {"no_reanimatecorpse", " reanimatecorpse "},
    {"no_heal_line", " healarmy heallivingarmy healhumanarmy "}, {"no_terrainscatter", " terrainscatter "}, {"no_fallbackfont", " fallbackfont "},
    {"no_terrainground", " terrainground "}, {"no_variantunit", " variantunit "},
    {"no_terrain_line", " terr andterr "},
    {"no_nearby_line", " nearby1req nearby3req nearby5req nearby7req nearby99req nonearby1req nonearby3req nonearby5req nonearby7req nonearby99req "},
};
static int isUnderRefusedLine(const char *reason) {
    char above[sizeof linesNow.aboveWord + 2];
    snprintf(above, sizeof above, " %s ", linesNow.aboveWord);
    for (size_t i = 0; linesNow.isAboveRefused && i < sizeof SECOND_LINE_REASONS / sizeof SECOND_LINE_REASONS[0]; i++)
        if (!strcmp(SECOND_LINE_REASONS[i].reason, reason) && strstr(SECOND_LINE_REASONS[i].first, above)) {
            memcpy(linesNow.word, linesNow.aboveWord, sizeof linesNow.word);
            return 1;
        }
    return 0;
}

static int isLateReason(const char *reason) {
    return !strcmp(reason, "no_raiseinto") || !strcmp(reason, "no_reanimateinto") || !strcmp(reason, "no_factionplane") || !strcmp(reason, "no_variantinto");
}

// ---- The refused lines --------------------------------------------------------------------------------
static int refusalLineNumber(const char *details) {
    int line = -1;
    if (sscanf(details, "line=%d", &line) == 1) return line;
    const char *at = strstr(details, " line=");
    return at && sscanf(at, " line=%d", &line) == 1 ? line : -1;
}

static const char *refusedLineArgs(const char *details) {
    int number = refusalLineNumber(details);
    return readLineNow.text && (number < 0 || number == G32(RVA_MOD_LINE)) ? readLineNow.text + strcspn(readLineNow.text, " \t") : NULL;
}

static void noteLineError(const char *word, const char *mod, const char *reason, const char *details) {
    if (isConsoleLineRunning() || previewLinesReading()) return;
    int number = refusalLineNumber(details), now = G32(RVA_MOD_LINE);
    const char *args = isLateReason(reason) ? NULL : refusedLineArgs(details);
    int reading = args != NULL, opens = reading && isBlockOpeningLine(readLineNow.text);
    char cause[MOD_NAME_MAX];
    if (opens) readBlockNow.refused = 1;
    if (reading) linesNow.isRefused = 1;
    ModError e = {.line = number >= 0 ? number : reading ? now : 0, .found = reading, .level = modPassLevel};
    if (!strcmp(mod, "-")) mod = readLineNow.text ? readLineNow.mod : "";
    if (!readRefusalField(&(LineRefusal){word, reason, details, args}, "cause", 5, cause, sizeof cause)) cause[0] = '\0';
    int list = fullListOf(word, reason, cause);
    if (list >= 0 && mod[0]) noteTableLeftOut(LEFT_OUT_LISTS + list, mod);
    for (size_t i = 0; i < sizeof FULL_TABLE_REASONS / sizeof FULL_TABLE_REASONS[0]; i++)
        if (!strcmp(FULL_TABLE_REASONS[i].full, reason) && (list >= 0 || strncmp(reason, "too_many_", 9))) fullTablesNow |= 1u << i;
    latestRefusal.line = e.line;
    snprintf(latestRefusal.mod, sizeof latestRefusal.mod, "%s", mod);
    latestRefusal.logOnly = isLogOnlyReason(reason) || isAfterFullTable(reason) || (reading && isUnderRefusedLine(reason)) ||
                            list >= 0 || (cause[0] && strcmp(cause, CAUSE_ALL_MODS) && !isToldWithCause(reason));
    if (latestRefusal.logOnly) return;
    if (readBlockNow.refused && !strcmp(readBlockNow.mod, mod) && readBlockNow.file == modFileNow() && !strncmp(reason, "no_", 3) &&
        (strstr(reason, "_block") || !strcmp(reason, "no_name_list") || !strcmp(reason, "no_bless_pool") || !strcmp(reason, "no_corpse_type")) &&
        reading && !opens)
        return;
    lineErrorText(&(LineRefusal){word, reason, details, args}, e.text, sizeof e.text);
    if (!e.text[0]) return;
    snprintf(e.mod, sizeof e.mod, "%s", mod);
    snprintf(e.word, sizeof e.word, "%s", word);
    snprintf(e.file, sizeof e.file, "%s", (const char *)GAME_PTR(RVA_EVENT_FILE));
    if (reading) snprintf(e.source, sizeof e.source, "%.*s", (int)strcspn(readLineNow.text, "\r\n"), readLineNow.text), endAtWholeLetter(e.source, sizeof e.source);
    if (!e.mod[0] && !e.file[0]) return;
    for (int i = lineErrorCount - 1; i >= 0; i--)
        if (lineErrors[i].line == e.line && !strcmp(lineErrors[i].text, e.text) && !strcmp(lineErrors[i].mod, e.mod) && !strcmp(lineErrors[i].file, e.file))
            return;
    if (!growList((void **)&lineErrors, &lineErrorCapacity, lineErrorCount + 1, sizeof *lineErrors)) return;
    lineErrors[lineErrorCount++] = e;
    modErrorVersion++;
}

static void consoleRefusalText(const char *word, const char *reason, const char *details, char *out, size_t size) {
    const LineRefusal r = {word, reason, details, refusedLineArgs(details)};
    lineErrorText(&r, out, size);
    if (!out[0]) writeRefusalSentence(&r, strncmp(reason, "out_of_", 7) ? "mod command '{word}' did nothing" : "No room left for {word}", out, size);
}

// ---- A line in its file ----------------------------------------------------------------------------------
static struct { char path[MAX_PATH]; char *text; } *errorFiles;
static int errorFileCount, errorFileCapacity;

static const char *errorFileText(const char *path) {
    for (int i = 0; i < errorFileCount; i++)
        if (!strcmp(errorFiles[i].path, path)) return errorFiles[i].text;
    if (!growList((void **)&errorFiles, &errorFileCapacity, errorFileCount + 1, sizeof *errorFiles)) return NULL;
    char *text = NULL;
    FILE *f = fopen(path, "rb");
    long size = f && !fseek(f, 0, SEEK_END) ? ftell(f) : -1;
    if (size >= 0 && !fseek(f, 0, SEEK_SET) && (text = malloc((size_t)size + 1))) text[fread(text, 1, (size_t)size, f)] = '\0';
    if (f) fclose(f);
    snprintf(errorFiles[errorFileCount].path, sizeof errorFiles[0].path, "%s", path);
    errorFiles[errorFileCount++].text = text;
    return text;
}
static void dropErrorFiles(void) {
    for (int i = 0; i < errorFileCount; i++) free(errorFiles[i].text);
    errorFileCount = 0;
}

static int readFileLine(const char *path, int number, char *out, size_t size) {
    const char *text = path[0] ? errorFileText(path) : NULL;
    for (int i = 1; text && i < number; i++) text = strchr(text, '\n') ? strchr(text, '\n') + 1 : NULL;
    if (!text || number < 1) return 0;
    size_t n = strcspn(text, "\r\n"), prefix = sizeof SIDECAR_LINE_PREFIX - 1;
    while (n && isspace((unsigned char)*text)) text++, n--;
    if (n >= prefix && !strncmp(text, SIDECAR_LINE_PREFIX, prefix)) text += prefix, n -= prefix;
    while (n && isspace((unsigned char)*text)) text++, n--;
    while (n && isspace((unsigned char)text[n - 1])) n--;
    snprintf(out, size, "%.*s", (int)n, text);
    endAtWholeLetter(out, size);
    return 1;
}

static int errorLineIsIn(ModError *e, const char *path) {
    char line[sizeof e->source];
    size_t n = strlen(e->word);
    if (!readFileLine(path, e->line, line, sizeof line) || !n || strncmp(line, e->word, n) || (line[n] && !isspace((unsigned char)line[n]))) return 0;
    snprintf(e->source, sizeof e->source, "%s", line);
    snprintf(e->file, sizeof e->file, "%s", path);
    return e->found = 1;
}

static void findLineErrorFile(ModError *e) {
    int mod = e->mod[0] ? modIndexByName(e->mod) : -1;
    char path[MAX_PATH];
    if (e->found || (e->line > 0 && errorLineIsIn(e, e->file))) return;
    e->file[0] = '\0', e->found = 1;
    if (mod < 0 || e->line <= 0) return;
    if (buildPath(path, sizeof path, __func__, "%s/%s" SIDECAR_SUFFIX, modFolder(mod), e->mod) && errorLineIsIn(e, path)) return;
    if (buildPath(path, sizeof path, __func__, "%s/%s" MOD_FILE_SUFFIX, modFolder(mod), e->mod) && errorLineIsIn(e, path)) return;
    for (int i = 0; i < includeLabelCount; i++)
        if (buildPath(path, sizeof path, __func__, "%s%s", modFolder(mod), includeLabelText(i)) && errorLineIsIn(e, path)) return;
}

// ---- The passes ------------------------------------------------------------------------------------------
static void modErrorsBeforePass(int level) {
    int kept = 0;
    modPassLevel = level;
    readBlockNow.refused = 0;
    memset(&linesNow, 0, sizeof linesNow);
    if (level == 2) fullTablesNow = 0, clearListsLeftOut();
    for (int i = 0; i < lineErrorCount; i++) {
        ModError *e = &lineErrors[i];
        int inPlay = e->level == 3 || !e->level;
        char line[sizeof e->source];
        if (!inPlay && e->level == level) continue;
        if (inPlay && level == 2 && e->found && e->file[0] && (!readFileLine(e->file, e->line, line, sizeof line) || strncmp(line, e->source, strlen(e->source)))) continue;
        lineErrors[kept++] = *e;
    }
    dropErrorFiles();
    if (kept != lineErrorCount) modErrorVersion++;
    lineErrorCount = kept;
}
static void modErrorsAfterPass(void) { modPassLevel = 0, modErrorVersion++; }

// ---- One list ----------------------------------------------------------------------------------------------
static ModError *modErrors;
static int modErrorCount, modErrorCapacity;

static void collectModError(const char *mod, const char *file, int line, int script, const char *text, const char *source, int level) {
    if (mod[0] && !modEnabledByName(mod)) return;
    if (!strncmp(text, "No monster called ", 18) && isAfterFullTable("unknown_monster")) return;
    if (isUnknownNameText(text) && modMissesRequirement(mod)) return;
    if (!growList((void **)&modErrors, &modErrorCapacity, modErrorCount + 1, sizeof *modErrors)) return;
    ModError *e = &modErrors[modErrorCount];
    memset(e, 0, sizeof *e);
    snprintf(e->mod, sizeof e->mod, "%s", mod);
    snprintf(e->file, sizeof e->file, "%s", file);
    snprintf(e->text, sizeof e->text, "%s", text);
    snprintf(e->source, sizeof e->source, "%s", source);
    e->line = line, e->script = script, e->level = level, e->order = modErrorCount, e->found = 1;
    modErrorCount++;
}

static int isSameErrorFile(const char *a, const char *b) { return !strcasecmp(planeFileBaseName(a), planeFileBaseName(b)); }

static void errorFilePath(const char *mod, const char *name, char *out, size_t size) {
    int index = modIndexByName(mod);
    if (index < 0 || snprintf(out, size, "%s/%s", modFolder(index), name) >= (int)size) snprintf(out, size, "%s", name);
}

static int compareModErrors(const void *a, const void *b) {
    const ModError *x = a, *y = b;
    int by = x->script - y->script;
    if (!by) by = _stricmp(x->mod, y->mod);
    if (!by) by = strcmp(x->file, y->file);
    if (!by) by = x->line - y->line;
    return by ? by : x->order - y->order;
}

static void collectModErrors(void) {
    char path[MAX_PATH], text[MOD_ERROR_TEXT];
    finishReading();
    finishSpellBlock();
    noteScriptPlaneNames();
    modErrorCount = 0;
    for (int i = 0; i < badLineCount; i++) {
        const char *in = strchr(badLines[i].file, '/');
        errorFilePath(badLines[i].mod, in ? in + 1 : badLines[i].file, path, sizeof path);
        collectModError(badLines[i].mod, path, badLines[i].line, 0, badLines[i].what, badLines[i].source, 1);
    }
    for (int i = 0; i < spellProblemCount; i++) {
        const SpellProblem *p = &spellProblems[i];
        char name[MOD_NAME_MAX + INCLUDE_FILE_MAX + 2];
        snprintf(name, sizeof name, "%s%s", *p->file == '/' ? "" : p->mod, *p->file == '/' ? p->file + 1 : p->file);
        errorFilePath(p->mod, name, path, sizeof path);
        collectModError(p->mod, path, p->line, 0, p->text, "", 2);
    }
    for (int k = 0; k < 2; k++)
        for (int i = 0; i < planeProblemCount[k]; i++) {
            const PlaneProblem *p = &planeProblems[k][i];
            collectModError(p->mod, p->file, p->line, p->script, p->text, "", 2);
        }
    for (int i = 0; i < namedPlaneCount; i++) {
        const NamedPlane *p = &namedPlanes[i];
        if (!isPlaneNameMissing(p->name)) continue;
        const char *refusedIn = refusedPlaneMod(p->name);
        if (refusedIn && (strcmp(refusedIn, p->mod) || isAfterFullTable("unknown_plane"))) continue;
        if (refusedIn) snprintf(text, sizeof text, PLANE_REFUSED_FORMAT(LOG_SHOWN_PATH), p->name);
        else snprintf(text, sizeof text, "No plane called '%s'", p->name);
        collectModError(p->mod, p->file, p->line, p->script, text, "", 2);
    }
    for (int i = 0; i < entryCount; i++)
        if (entries[i]->type == ENTRY_LEFT_OUT) collectModError(entries[i]->mod, entries[i]->section, 0, 1, entries[i]->problem, "", 0);
    int own = modErrorCount;
    for (int i = 0; i < lineErrorCount; i++) {
        ModError *e = &lineErrors[i];
        findLineErrorFile(e);
        int told = 0;
        for (int k = 0; k < own && !told; k++) {
            if (strcmp(modErrors[k].mod, e->mod)) continue;
            int sameLine = modErrors[k].line == e->line && !modErrors[k].script && (!e->file[0] || isSameErrorFile(modErrors[k].file, e->file));
            if (sameLine && !modErrors[k].source[0]) snprintf(modErrors[k].source, sizeof modErrors[k].source, "%s", e->source);
            told = sameLine || !strcmp(modErrors[k].text, e->text);
        }
        for (int k = own; k < modErrorCount && !told; k++)
            told = modErrors[k].line == e->line && !strcmp(modErrors[k].text, e->text) && !strcmp(modErrors[k].mod, e->mod) && !strcmp(modErrors[k].file, e->file);
        if (!told) collectModError(e->mod, e->file, e->line, 0, e->text, e->source, e->level);
    }
    dropErrorFiles();
    qsort(modErrors, (size_t)modErrorCount, sizeof *modErrors, compareModErrors);
}

static const char *modErrorMod(int i) { return i < modErrorCount ? modErrors[i].mod : NULL; }

static int modErrorsOf(const char *mod) {
    int count = 0;
    for (int i = 0; i < modErrorCount; i++) count += !_stricmp(modErrors[i].mod, mod);
    return count;
}

// ---- The box ------------------------------------------------------------------------------------------------
static void shownErrorPath(const char *path, char *out, size_t size) {
    const char *from = path;
    if (strlen(path) > MOD_ERROR_PATH) {
        int parts = 0;
        for (const char *c = path + strlen(path); c > path && parts < 2; c--)
            if (c[-1] == '/' || c[-1] == '\\') from = c, parts++;
    }
    snprintf(out, size, "%s%.*s", from == path ? "" : ".../", (int)textCutLength(from, MOD_ERROR_PATH), from);
}

static size_t modErrorsText(char *text, size_t size) {
    size_t n = 0;
    char path[MOD_ERROR_PATH + 8];
    text[0] = '\0';
    for (int i = 0; i < modErrorCount && i < MOD_ERROR_ENTRIES; i++) {
        const ModError *e = &modErrors[i];
        shownErrorPath(e->file[0] ? e->file : e->mod, path, sizeof path);
        appendText(text, size, &n, "%sError in %s '%s'", n ? "\n\n" : "", e->script ? "script" : "mod", path);
        if (e->line > 0) appendText(text, size, &n, " at line %d", e->line);
        appendText(text, size, &n, "\n\n%s", e->text);
    }
    if (modErrorCount > MOD_ERROR_ENTRIES) appendText(text, size, &n, "\n\n...and %d more, on each mod's page in Mod Settings.", modErrorCount - MOD_ERROR_ENTRIES);
    return n;
}

static struct { unsigned int hash; int inPlay; } *shownErrors;
static int shownErrorCount, shownErrorCapacity, shownErrorsRead;

static unsigned int modErrorHash(const ModError *e) {
    char key[MOD_NAME_MAX + 256 + MOD_ERROR_TEXT];
    snprintf(key, sizeof key, "%s\n%.200s\n%d\n%s", e->mod, planeFileBaseName(e->file), e->line, e->text);
    return gameWordHash(key);
}
static int isModErrorShown(unsigned int hash) {
    for (int i = 0; i < shownErrorCount; i++)
        if (shownErrors[i].hash == hash) return 1;
    return 0;
}
static void addShownModError(unsigned int hash, int inPlay) {
    if (isModErrorShown(hash) || !growList((void **)&shownErrors, &shownErrorCapacity, shownErrorCount + 1, sizeof *shownErrors)) return;
    shownErrors[shownErrorCount].hash = hash;
    shownErrors[shownErrorCount++].inPlay = inPlay;
}

static void readShownModErrors(void) {
    if (shownErrorsRead) return;
    shownErrorsRead = 1;
    char path[MAX_PATH], line[64], kind;
    unsigned int hash;
    FILE *f = coe5seUserFile(MOD_ERRORS_SHOWN, path, sizeof path) ? fopen(path, "r") : NULL;
    if (!f) return;
    while (shownErrorCount < MOD_ERRORS_SHOWN_MAX && fgets(line, sizeof line, f))
        if (sscanf(line, "%8x %c", &hash, &kind) == 2) addShownModError(hash, kind == 'p');
    fclose(f);
}
static void writeShownModErrors(void) {
    char path[MAX_PATH];
    if (!coe5seUserFile(MOD_ERRORS_SHOWN, path, sizeof path)) return;
    FILE *f = fopen(path, "w");
    int ok = f && fputs("The mod errors CoE5SE's box has shown. Delete this file to see them again.\n", f) >= 0;
    for (int i = shownErrorCount > MOD_ERRORS_SHOWN_MAX ? shownErrorCount - MOD_ERRORS_SHOWN_MAX : 0; ok && i < shownErrorCount; i++)
        ok = fprintf(f, "%08x %c\n", shownErrors[i].hash, shownErrors[i].inPlay ? 'p' : 'r') > 0;
    if (f && fclose(f)) ok = 0;
    if (!ok) writeLogWarning("mod_errors_shown_not_written", "reason=write_failed path=%s", path);
}

static int countNewModErrors(void) {
    int fresh = 0;
    readShownModErrors();
    for (int i = 0; i < modErrorCount; i++) fresh += !isModErrorShown(modErrorHash(&modErrors[i]));
    return fresh;
}

static void rememberModErrors(void) {
    int kept = 0, fresh = countNewModErrors(), before = shownErrorCount;
    for (int i = 0; i < shownErrorCount; i++) {
        int listed = shownErrors[i].inPlay;
        for (int k = 0; k < modErrorCount && !listed; k++) listed = modErrorHash(&modErrors[k]) == shownErrors[i].hash;
        if (listed) shownErrors[kept++] = shownErrors[i];
    }
    shownErrorCount = kept;
    for (int i = 0; i < modErrorCount; i++)
        addShownModError(modErrorHash(&modErrors[i]), !modErrors[i].script && (modErrors[i].level == 3 || !modErrors[i].level));
    if (fresh || kept != before) writeShownModErrors();
}

static unsigned int modErrorsStamp(void) {
    const int parts[] = {(int)modErrorVersion, (int)leftOutVersion, badLineCount, spellProblemCount, planeProblemCount[0], planeProblemCount[1],
                         namedPlaneCount, planeShapeDeclarationCount, customPlaneCount, refusedPlaneCount, factionCount, entryCount};
    unsigned int hash = 2166136261u;
    for (size_t i = 0; i < sizeof parts / sizeof parts[0]; i++) hash = (hash ^ (unsigned int)parts[i]) * 16777619u;
    return hash ? hash : 1;
}

static unsigned int checkedModErrors;
static int (*showErrorsBox)(const char *title, const char *text) = okBox;
static void popupModErrors(void) {
    static char text[POPUP_TEXT_SIZE];
    unsigned int stamp = modErrorsStamp();
    if (stamp == checkedModErrors) return;
    collectModErrors();
    checkedModErrors = modErrorsStamp();
    logMissingPlanes();
    int fresh = countNewModErrors();
    if (fresh) {
        modErrorsText(text, sizeof text);
        writeLog("mod_error_popup", "entries=%d new=%d", modErrorCount, fresh);
        showErrorsBox("CoE5SE: Mod Error", text);
    }
    if (!isTextOnly()) rememberModErrors();
}

static void logModErrorsWithoutMenu(int level) {
    static unsigned int logged;
    unsigned int stamp = modErrorsStamp();
    if (level != 2 || !startupFinished || menuFrames || stamp == logged) return;
    collectModErrors();
    logged = modErrorsStamp();
    logMissingPlanes();
    if (modErrorCount) writeLogWarning("mod_errors_not_shown", "reason=no_main_menu entries=%d new=%d", modErrorCount, countNewModErrors());
}

// ---- The mod's page ---------------------------------------------------------------------------------------------
#define MOD_ERROR_ROW 56
static int modErrorRow(const ModError *e, char *out, size_t size) {
    char whole[MOD_ERROR_TEXT + 32];
    size_t n = 0;
    whole[0] = '\0';
    if (e->line > 0) appendText(whole, sizeof whole, &n, "Line %d: ", e->line);
    appendText(whole, sizeof whole, &n, "%s", e->text);
    int fits = textCutLength(whole, MOD_ERROR_ROW) == strlen(whole);
    snprintf(out, size, "%.*s%s", (int)textCutLength(whole, fits ? MOD_ERROR_ROW : MOD_ERROR_ROW - 3), whole, fits ? "" : "...");
    return fits;
}

static void drawModErrors(const char *mod, int first, int count, int continued) {
    char row[MOD_ERROR_ROW * 4 + 4], tip[MAX_PATH + sizeof modErrors[0].source + MOD_ERROR_TEXT + 64], title[64];
    if (continued) continuedTitle("Lines left out", title, sizeof title);
    else snprintf(title, sizeof title, "Lines left out");
    api->ui->sectionBegin(title);
    for (int i = 0, at = 0; i < modErrorCount; i++) {
        const ModError *e = &modErrors[i];
        if (_stricmp(e->mod, mod) || at++ < first || at > first + count) continue;
        int fits = modErrorRow(e, row, sizeof row);
        api->ui->text(0, row);
        snprintf(tip, sizeof tip, "%s%s%s%sIn %.240s.", e->source, e->source[0] ? "\n\n" : "", fits ? "" : e->text, fits ? "" : "\n\n",
                 e->file[0] ? e->file : e->mod);
        api->ui->tooltip(tip);
    }
    api->ui->sectionEnd();
}
