#pragma once

#define ORTERR_WORD               "orterr"
#define ANDTERR_WORD              "andterr"
#define ORNEARBY_WORD             "ornearby"
#define RITUAL_TERRAIN_ANY        (-1)
#define RITUAL_TERRAIN_TEXT_SIZE  400

typedef struct { int at, count; } RitualTerrainRule;

typedef enum { TERRAIN_LINE_NONE, TERRAIN_LINE_TERR, TERRAIN_LINE_AND, TERRAIN_LINE_NEARBY, TERRAIN_LINE_FULL, TERRAIN_LINE_LOST } TerrainLineKind;
typedef struct {
    TerrainLineKind kind;
    int ritual;
    char word[16];
} RitualTerrainLine;

static struct {
    RitualTerrainRule *rules;
    int ruleCount, ruleCapacity;
    int *codes;
    int codeCount, codeCapacity;
    RitualTerrainLine here, nearby;
    int *read;
    int readCapacity;
    int terrBefore, effectBefore;
} ritualTerrains;

// ---- The rules ----------------------------------------------------------------------------------------
static int isTerrainRule(long long code) {
    return code <= RITUAL_TERRAIN_RULE && RITUAL_TERRAIN_RULE - code < ritualTerrains.ruleCount;
}

static const int *terrainRuleCodes(int code, int *single, int *count) {
    if (isTerrainRule(code)) {
        const RitualTerrainRule *rule = &ritualTerrains.rules[RITUAL_TERRAIN_RULE - code];
        *count = rule->count;
        return ritualTerrains.codes + rule->at;
    }
    *single = code;
    *count = code != RITUAL_TERRAIN_ANY;
    return single;
}

static int firstTerrainLineCount(int code) {
    int single, count, n = 0;
    const int *codes = terrainRuleCodes(code, &single, &count);
    while (n < count && codes[n] != RITUAL_TERRAIN_ANY) n++;
    return n;
}

static int makeTerrainRule(int code, int at, int dropCount, const int *added, int addedCount) {
    int single, count;
    terrainRuleCodes(code, &single, &count);
    int needed = count - dropCount + addedCount;
    if (!growList((void **)&ritualTerrains.codes, &ritualTerrains.codeCapacity, ritualTerrains.codeCount + needed, sizeof *ritualTerrains.codes) ||
        !growList((void **)&ritualTerrains.rules, &ritualTerrains.ruleCapacity, ritualTerrains.ruleCount + 1, sizeof *ritualTerrains.rules))
        return 0;
    const int *codes = terrainRuleCodes(code, &single, &count);
    int *made = ritualTerrains.codes + ritualTerrains.codeCount;
    if (at) memcpy(made, codes, (size_t)at * sizeof *made);
    if (addedCount) memcpy(made + at, added, (size_t)addedCount * sizeof *made);
    int rest = count - at - dropCount;
    if (rest) memcpy(made + at + addedCount, codes + at + dropCount, (size_t)rest * sizeof *made);
    ritualTerrains.rules[ritualTerrains.ruleCount] = (RitualTerrainRule){ritualTerrains.codeCount, needed};
    ritualTerrains.codeCount += needed;
    return RITUAL_TERRAIN_RULE - ritualTerrains.ruleCount++;
}

static int terrainRuleOf(const int *codes, int count) {
    for (int i = 0; i < ritualTerrains.ruleCount; i++)
        if (ritualTerrains.rules[i].count == count && !memcmp(ritualTerrains.codes + ritualTerrains.rules[i].at, codes, (size_t)count * sizeof *codes))
            return RITUAL_TERRAIN_RULE - i;
    return makeTerrainRule(RITUAL_TERRAIN_ANY, 0, 0, codes, count);
}

static int terrainMatchHook(int code, int x, int y);
static int matchTerrainRule(int code, int x, int y) {
    int single, count, isHeld = 0, isEmpty = 1;
    const int *codes = terrainRuleCodes(code, &single, &count);
    for (int i = 0; i <= count; i++) {
        if (i == count || codes[i] == RITUAL_TERRAIN_ANY) {
            if (!isEmpty && !isHeld) return 0;
            isHeld = 0, isEmpty = 1;
            continue;
        }
        isEmpty = 0;
        if (!isHeld) isHeld = terrainMatchHook(codes[i], x, y) != 0;
    }
    return 1;
}

// ---- The names ----------------------------------------------------------------------------------------
static void (*gameTerrainName)(int code);

static void readTerrainPartName(int code, int isShown, char *out, size_t size) {
    static char shown[TRANSLATED_SIZE];
    char name[TERRAIN_NAME_TEXT_SIZE];
    int isNot = code >= TERRAIN_MATCH_NOT + TERRAIN_MATCH_CODE_MIN;
    if (isNot) code -= TERRAIN_MATCH_NOT;
    gameTerrainName(code);
    snprintf(name, sizeof name, "%.*s", (int)sizeof name - 1, (const char *)(gameBase + RVA_TERRAIN_NAME_TEXT));
    snprintf(shown, sizeof shown, "%s", name);
    if (isShown) translateText(name, shown, sizeof shown);
    const char *article = isShown && code >= 0 && !strcmp(shown, name) ? "a " : "";
    snprintf(out, size, "%s%s%.150s", isNot ? "not " : "", article, shown);
    endAtWholeLetter(out, size);
}

static void readTerrainRuleText(int code, int isShown, char *out, size_t size) {
    int single, count, isLineStart = 0, needsComma = 0;
    const int *codes = terrainRuleCodes(code, &single, &count);
    char part[200];
    for (int i = 0; i < count; i++) {
        if (codes[i] == RITUAL_TERRAIN_ANY) continue;
        readTerrainPartName(codes[i], isShown, part, sizeof part);
        needsComma |= strstr(part, " or ") || strstr(part, " and ") || (i && codes[i - 1] != RITUAL_TERRAIN_ANY);
    }
    size_t used = 0;
    out[0] = 0;
    for (int i = 0; i < count; i++) {
        if (codes[i] == RITUAL_TERRAIN_ANY) {
            isLineStart = 1;
            continue;
        }
        readTerrainPartName(codes[i], isShown, part, sizeof part);
        const char *joint = !used ? "" : !isLineStart ? " or " : needsComma ? ", and " : " and ";
        if (used + strlen(joint) + strlen(part) + sizeof "..." > size) {
            snprintf(out + used, size - used, "...");
            return;
        }
        used += (size_t)snprintf(out + used, size - used, "%s%s", joint, part);
        isLineStart = 0;
    }
}

static const char *shownTerrainRuleText(const char *text) {
    static char shown[RITUAL_TERRAIN_TEXT_SIZE];
    char *game = (char *)(gameBase + RVA_TERRAIN_NAME_TEXT), before[TERRAIN_NAME_TEXT_SIZE];
    int code;
    if (text != game || !ritualTerrains.ruleCount || sscanf(text, "No terrain (%d)", &code) != 1 || !isTerrainRule(code)) return NULL;
    memcpy(before, game, sizeof before);
    readTerrainRuleText(code, 1, shown, sizeof shown);
    memcpy(game, before, sizeof before);
    return shown;
}

// ---- The AI's bad time test --------------------------------------------------------------------------
static int (*gameRitualBadTime)(int commander, int ritual, int x, int y);
static int ritualBadTimeHook(int commander, int ritual, int x, int y) {
    int *terrain = ritual >= 0 && ritual < ritualSlotCount() ? (int *)(ritualWordRecord(ritual) + RITUAL_TERRAIN) : NULL;
    int unit = commander >= 0 && commander < COMMANDER_TABLE_MAX ? G32(RVA_COMMANDERS + (size_t)commander * COMMANDER_SIZE) : -1;
    if (!terrain || !isTerrainRule(*terrain)) return gameRitualBadTime(commander, ritual, x, y);
    int atX = x, atY = y;
    if (x == -1 && y == -1 && unit >= 0 && unit < UNIT_TABLE_MAX)
        atX = G32(RVA_UNIT_X + (size_t)unit * UNIT_SIZE), atY = G32(RVA_UNIT_X + 4 + (size_t)unit * UNIT_SIZE);
    if (atX < 0 || atX >= MAP_COLUMNS_MAX || atY < 0 || atY >= MAP_COLUMN_SQUARES) return gameRitualBadTime(commander, ritual, x, y);
    int here = G16(RVA_SQUARE_RECORDS + ((size_t)atX * MAP_COLUMN_SQUARES + (size_t)atY) * SQUARE_SIZE + SQUARE_TERRAIN_TYPE);
    int rule = *terrain, single, count, isNamed = 0;
    const int *codes = terrainRuleCodes(rule, &single, &count);
    for (int i = 0; i < count; i++) isNamed |= codes[i] == here && here >= 0;
    if (isNamed) *terrain = here;
    int answer = gameRitualBadTime(commander, ritual, x, y);
    *terrain = rule;
    return answer;
}

// ---- The .c5m lines -------------------------------------------------------------------------------------
static int currentTerrainRitual(void) {
    int ritual = G32(RVA_RITUAL_CURRENT);
    return ritual >= 0 && ritual < ritualSlotCount() ? ritual : -1;
}

static int nearbyWordEffect(const char *line, size_t len) {
    if (*line != 'n') return 0;
    for (int id = RITUAL_FX_NONEARBY1REQ; id < RITUAL_FX_NONEARBY1REQ + 10; id++) {
        const char *word = ritualEffectWord(id);
        if (word && spellWordIs(line, len, word)) return id;
    }
    return 0;
}

static void noteTerrainLine(RitualTerrainLine *line, TerrainLineKind kind, int ritual, const char *word, size_t len) {
    line->kind = kind, line->ritual = ritual;
    snprintf(line->word, sizeof line->word, "%.*s", (int)len, word);
}

static long long *lastNearbyValue(unsigned char *record) {
    long long *value = NULL;
    for (int s = 0; s < RITUAL_FX_MAX && ritualWordEffect(record, s)[0]; s++) {
        long long *effect = ritualWordEffect(record, s);
        if (isNearbyEffect(effect[0])) value = effect + 1;
    }
    return value;
}

static void ritualTerrainsBeforePass(int level) {
    if (level != 2) return;
    ritualTerrains.ruleCount = ritualTerrains.codeCount = 0;
    ritualTerrains.here.kind = ritualTerrains.nearby.kind = TERRAIN_LINE_NONE;
}

static void ritualTerrainBeforeLine(int level) {
    int ritual = currentTerrainRitual();
    if (level != 2 || ritual < 0) return;
    unsigned char *record = ritualWordRecord(ritual);
    ritualTerrains.terrBefore = *(const int *)(record + RITUAL_TERRAIN);
    ritualTerrains.effectBefore = 0;
    while (ritualTerrains.effectBefore < RITUAL_FX_MAX && ritualWordEffect(record, ritualTerrains.effectBefore)[0]) ritualTerrains.effectBefore++;
}

static void ritualTerrainAfterLine(const char *line, size_t len, int mod, int level) {
    if (level != 2) return;
    if (spellWordIs(line, len, "newritual") || spellWordIs(line, len, "selectritual") || spellWordIs(line, len, "copyritual")) {
        ritualTerrains.here.kind = ritualTerrains.nearby.kind = TERRAIN_LINE_NONE;
        return;
    }
    int ritual = currentTerrainRitual(), effect = ritual >= 0 ? nearbyWordEffect(line, len) : 0;
    if (effect) {
        int at = ritualTerrains.effectBefore;
        int isAdded = at < RITUAL_FX_MAX && ritualWordEffect(ritualWordRecord(ritual), at)[0] == effect;
        if (isAdded && isTerrainRuleNumber(ritualWordEffect(ritualWordRecord(ritual), at)[1]))
            ritualWordEffect(ritualWordRecord(ritual), at)[1] = RITUAL_TERRAIN_NONE;
        noteTerrainLine(&ritualTerrains.nearby, at >= RITUAL_FX_MAX ? TERRAIN_LINE_FULL : isAdded ? TERRAIN_LINE_NEARBY : TERRAIN_LINE_LOST, ritual, line, len);
        return;
    }
    if (ritual < 0 || !spellWordIs(line, len, "terr")) return;
    noteTerrainLine(&ritualTerrains.here, TERRAIN_LINE_TERR, ritual, line, len);
    int *terrain = (int *)(ritualWordRecord(ritual) + RITUAL_TERRAIN), before = ritualTerrains.terrBefore, single, count;
    const char *args = line + len;
    long long given;
    if (isTerrainRuleNumber(*terrain) && (*terrain != before || (readSpellNumber(&args, &given) && isTerrainRuleNumber(given))))
        *terrain = RITUAL_TERRAIN_NONE;
    int first = firstTerrainLineCount(before);
    terrainRuleCodes(before, &single, &count);
    if (first == count) return;
    int made = makeTerrainRule(before, 0, first, terrain, *terrain != RITUAL_TERRAIN_ANY);
    if (made) *terrain = made;
    else refuseC5mLine("terr", spellModName(mod), "out_of_memory", "line=%d", G32(RVA_MOD_LINE));
}

static int readTerrainWordCodes(const char *word, const char *args, int mod) {
    const char *p = args;
    int count = 0;
    do {
        skipSpaces(&p);
        const char *text = p;
        int length = (int)strcspn(p, " \t\r\n");
        long long value;
        int isNumber = readSpellNumber(&p, &value);
        if (!isNumber || value == RITUAL_TERRAIN_ANY || !isTerrainMatchCode(value)) {
            refuseC5mLine(word, spellModName(mod), isNumber ? "bad_terrain" : "bad_value", "line=%d value=%.*s text=%.40s min=%d max=%d", G32(RVA_MOD_LINE),
                          length < 40 ? length : 40, text, args, TERRAIN_MATCH_CODE_MIN, TERRAIN_TABLE_MAX - 1);
            return 0;
        }
        if (!growList((void **)&ritualTerrains.read, &ritualTerrains.readCapacity, count + 1, sizeof *ritualTerrains.read)) {
            refuseC5mLine(word, spellModName(mod), "out_of_memory", "line=%d", G32(RVA_MOD_LINE));
            return 0;
        }
        ritualTerrains.read[count++] = (int)value;
    } while (!isLineEnd(p));
    return count;
}

static void andterrLine(const char *args, int mod, int level) {
    if (level != 2) return;
    int ritual = currentTerrainRitual(), added[2] = {RITUAL_TERRAIN_ANY, 0};
    if (ritual < 0) {
        refuseC5mLine(ANDTERR_WORD, spellModName(mod), "no_ritual", "line=%d", G32(RVA_MOD_LINE));
        return;
    }
    noteTerrainLine(&ritualTerrains.here, TERRAIN_LINE_LOST, ritual, ANDTERR_WORD, sizeof ANDTERR_WORD - 1);
    int read = readTerrainWordCodes(ANDTERR_WORD, args, mod);
    if (!read) return;
    if (read > 1) {
        refuseC5mLine(ANDTERR_WORD, spellModName(mod), "several_terrains", "line=%d value=%d text=%.40s", G32(RVA_MOD_LINE), ritualTerrains.read[1], args);
        return;
    }
    added[1] = ritualTerrains.read[0];
    int *terrain = (int *)(ritualWordRecord(ritual) + RITUAL_TERRAIN), single, count;
    terrainRuleCodes(*terrain, &single, &count);
    int made = makeTerrainRule(*terrain, count, 0, added, 2);
    if (!made) {
        refuseC5mLine(ANDTERR_WORD, spellModName(mod), "out_of_memory", "line=%d", G32(RVA_MOD_LINE));
        return;
    }
    *terrain = made;
    ritualTerrains.here.kind = TERRAIN_LINE_AND;
}

static void orterrLine(const char *args, int mod, int level) {
    if (level != 2) return;
    int ritual = currentTerrainRitual();
    if (ritual < 0) {
        refuseC5mLine(ORTERR_WORD, spellModName(mod), "no_ritual", "line=%d", G32(RVA_MOD_LINE));
        return;
    }
    int read = readTerrainWordCodes(ORTERR_WORD, args, mod);
    if (!read) return;
    unsigned char *record = ritualWordRecord(ritual);
    const RitualTerrainLine *above = &ritualTerrains.here;
    TerrainLineKind kind = above->ritual == ritual ? above->kind : TERRAIN_LINE_NONE;
    int *terrain = (int *)(record + RITUAL_TERRAIN), at = 0, single;
    if (kind == TERRAIN_LINE_AND) terrainRuleCodes(*terrain, &single, &at);
    else if (kind != TERRAIN_LINE_LOST) at = firstTerrainLineCount(*terrain);
    if (!at) {
        refuseC5mLine(ORTERR_WORD, spellModName(mod), kind == TERRAIN_LINE_TERR ? "terrain_anywhere" : "no_terrain_line", "line=%d ritual=%.48s needs=%s",
                      G32(RVA_MOD_LINE), (const char *)record, kind == TERRAIN_LINE_NONE ? "terr" : above->word);
        return;
    }
    int made = makeTerrainRule(*terrain, at, 0, ritualTerrains.read, read);
    if (made) *terrain = made;
    else refuseC5mLine(ORTERR_WORD, spellModName(mod), "out_of_memory", "line=%d", G32(RVA_MOD_LINE));
}

static void ornearbyLine(const char *args, int mod, int level) {
    if (level != 2) return;
    int ritual = currentTerrainRitual();
    if (ritual < 0) {
        refuseC5mLine(ORNEARBY_WORD, spellModName(mod), "no_ritual", "line=%d", G32(RVA_MOD_LINE));
        return;
    }
    int read = readTerrainWordCodes(ORNEARBY_WORD, args, mod);
    if (!read) return;
    unsigned char *record = ritualWordRecord(ritual);
    const RitualTerrainLine *above = &ritualTerrains.nearby;
    TerrainLineKind kind = above->ritual == ritual ? above->kind : TERRAIN_LINE_NONE;
    if (kind == TERRAIN_LINE_FULL) {
        refuseC5mLine(ORNEARBY_WORD, spellModName(mod), "too_many_effects", "line=%d ritual=%.48s max=%d needs=%s", G32(RVA_MOD_LINE),
                      (const char *)record, RITUAL_FX_MAX, above->word);
        return;
    }
    long long *value = kind == TERRAIN_LINE_NEARBY ? lastNearbyValue(record) : NULL;
    if (!value) {
        refuseC5mLine(ORNEARBY_WORD, spellModName(mod), "no_nearby_line", "line=%d ritual=%.48s needs=%s", G32(RVA_MOD_LINE), (const char *)record,
                      kind == TERRAIN_LINE_NONE ? "nearby" : above->word);
        return;
    }
    int base = *value ? (int)*value : RITUAL_TERRAIN_ANY, at = firstTerrainLineCount(base);
    if (!at) {
        refuseC5mLine(ORNEARBY_WORD, spellModName(mod), "terrain_anywhere", "line=%d ritual=%.48s needs=%s", G32(RVA_MOD_LINE), (const char *)record,
                      above->word);
        return;
    }
    int made = makeTerrainRule(base, at, 0, ritualTerrains.read, read);
    if (made) *value = made;
    else refuseC5mLine(ORNEARBY_WORD, spellModName(mod), "out_of_memory", "line=%d", G32(RVA_MOD_LINE));
}

static void ritualTerrainsInit(void) {
    gameTerrainName = GAME_FN(void (*)(int), RVA_TERRAIN_NAME);
    void *badTime = gameBase + RVA_AI_RITUAL_BAD_TIME;
    int match = gameTerrainMatch != NULL;
    int bad = match && fanpatchHookCreate(badTime, (void *)ritualBadTimeHook, (void **)&gameRitualBadTime) && fanpatchHookEnable(badTime, 1);
    int words = bad ? apiAddModCommand(ORTERR_WORD, orterrLine) + apiAddModCommand(ANDTERR_WORD, andterrLine) + apiAddModCommand(ORNEARBY_WORD, ornearbyLine) : 0;
    writeResultLog(words == 3, "ritual_terrains_installed", "match=%d bad_time=%d words=%d of 3", match, bad, words);
}
