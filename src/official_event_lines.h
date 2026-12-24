#pragma once
#include <stdlib.h>
#include "c5m_words.h"

#define OFFICIAL_EVENT_LINE_MAX  50000
#define OFFICIAL_EVENT_WORD_MAX  100
#define OFFICIAL_EVENT_VARS      10000
#define OFFICIAL_EVENT_TRIGGERS  64
#define OFFICIAL_MOD_FILES       500
#define OFFICIAL_VAR_VALUES      32
#define OFFICIAL_MADE_NAMES      512
#define OFFICIAL_ASKED_NAMES     256
#define OFFICIAL_TERRAINS        1000
#define OFFICIAL_MOD_TERRAIN     500
#define OFFICIAL_PLANES          11
#define OFFICIAL_LEARN_PASSES    32
#define OFFICIAL_EVENT_BLANKS    " \t\r\n"
#define OFFICIAL_WORD_IN(list, word) officialWordIn(list, sizeof list / sizeof list[0], word)

typedef struct {
    int count;
    char paths[OFFICIAL_MOD_FILES][MAX_PATH];
} OfficialModFiles;

typedef struct {
    int any, count;
    int values[OFFICIAL_VAR_VALUES];
} OfficialEventVar;

typedef struct {
    const OfficialModFiles *files;
    int (*gameHasText)(void *context, const char *text);
    void *context;
    int strict;
    int changed;
    OfficialEventVar vars[OFFICIAL_EVENT_VARS];
    unsigned char terrains[OFFICIAL_TERRAINS];
    int madeCount, askedCount;
    struct { char kind, text[48]; } made[OFFICIAL_MADE_NAMES];
    struct { char text[OFFICIAL_EVENT_WORD_MAX]; int found; } asked[OFFICIAL_ASKED_NAMES];
} OfficialEventRules;

typedef struct {
    int wantsYes;
    char word[24], rest[120];
} OfficialEventTrigger;

typedef struct {
    int turnFrom, turnTo;
    int count;
    OfficialEventTrigger triggers[OFFICIAL_EVENT_TRIGGERS];
} OfficialEvent;

static const char *const OFFICIAL_MAKING_ACTIONS[] __attribute__((unused)) = {"setvar", "addvar", "copyvar", "namesquare", "comname"};

typedef struct {
    int line;
    char message[160];
} OfficialEventError;

static __attribute__((unused)) char *officialCutModLine(char *line) {
    line[strcspn(line, "#")] = '\0';
    line += strspn(line, OFFICIAL_EVENT_BLANKS);
    size_t len = strlen(line);
    while (len && strchr(OFFICIAL_EVENT_BLANKS, line[len - 1])) line[--len] = '\0';
    return line;
}

static __attribute__((unused)) const char *officialFirstWord(const char *line, char word[OFFICIAL_EVENT_WORD_MAX]) {
    size_t len = strcspn(line, OFFICIAL_EVENT_BLANKS);
    snprintf(word, OFFICIAL_EVENT_WORD_MAX, "%.*s", (int)(len < OFFICIAL_EVENT_WORD_MAX ? len : OFFICIAL_EVENT_WORD_MAX - 1), line);
    return line + len + strspn(line + len, OFFICIAL_EVENT_BLANKS);
}

static __attribute__((unused)) int officialLineNumber(const char *text, int n) {
    int quoted = 0, inNumber = 0;
    const char *start = text;
    for (const char *c = text;; c++) {
        if (*c == '"') quoted = !quoted;
        if (!quoted) {
            if ((*c >= '0' && *c <= '9') || *c == '-') {
                if (!inNumber) start = c;
                inNumber = 1;
            } else if (inNumber) {
                if (n-- == 0) return (int)strtoll(start, NULL, 10);
                inNumber = 0;
            }
        }
        if (!*c) return -1;
    }
}

static __attribute__((unused)) void officialQuotedText(const char *text, char *out, size_t size) {
    const char *start = strchr(text, '"');
    size_t len = start ? strcspn(start + 1, "\"") : 0;
    snprintf(out, size, "%.*s", (int)(len < size ? len : size - 1), start ? start + 1 : "");
}

static __attribute__((unused)) int officialEventVar(int number) {
    return number < 0 ? 0 : number >= OFFICIAL_EVENT_VARS ? OFFICIAL_EVENT_VARS - 1 : number;
}

static __attribute__((unused)) int officialWordIn(const char *const *words, size_t count, const char *word) {
    for (size_t i = 0; i < count; i++)
        if (!strcmp(words[i], word)) return 1;
    return 0;
}

static __attribute__((unused)) void officialLearnVar(OfficialEventRules *rules, int number, int value, int any) {
    OfficialEventVar *var = &rules->vars[officialEventVar(number)];
    if (var->any || (!any && !value)) return;
    for (int i = 0; !any && i < var->count; i++)
        if (var->values[i] == value) return;
    if (any || var->count >= OFFICIAL_VAR_VALUES || value < -32768 || value > 32767) var->any = 1;
    else var->values[var->count++] = value;
    rules->changed = 1;
}

static __attribute__((unused)) int officialLabelsMatch(const char *a, const char *b) {
    if (*a == '!') a += strspn(a, "!0123456789");
    if (*b == '!') b += strspn(b, "!0123456789");
    return !_stricmp(a, b);
}

static __attribute__((unused)) int officialNameIsMade(const OfficialEventRules *rules, char kind, const char *name) {
    for (int i = 0; i < rules->madeCount; i++)
        if (rules->made[i].kind == kind && officialLabelsMatch(rules->made[i].text, name)) return 1;
    return 0;
}

static __attribute__((unused)) void officialLearnName(OfficialEventRules *rules, char kind, const char *rest) {
    char name[48];
    officialQuotedText(rest, name, kind == 's' ? 32 : sizeof name);
    if (!name[0] || rules->madeCount >= OFFICIAL_MADE_NAMES || officialNameIsMade(rules, kind, name)) return;
    rules->made[rules->madeCount].kind = kind;
    snprintf(rules->made[rules->madeCount++].text, sizeof name, "%s", name);
    rules->changed = 1;
}

static __attribute__((unused)) void officialLearnLine(OfficialEventRules *rules, int inEvent, const char *word, const char *rest) {
    static const char *const RITUAL[] = {"seteventvar", "addeventvar", "subeventvar"};
    int first = officialLineNumber(rest, 0), second = officialLineNumber(rest, 1);
    if (!strcmp(word, "namesquare") || !strcmp(word, "cityname")) officialLearnName(rules, 's', rest);
    else if (!strcmp(word, "comname")) officialLearnName(rules, 'c', rest);
    else if (inEvent && !strcmp(word, "setvar")) officialLearnVar(rules, first, second, 0);
    else if (inEvent && !strcmp(word, "addvar")) officialLearnVar(rules, first, second, second != 0);
    else if (inEvent && !strcmp(word, "copyvar")) {
        const OfficialEventVar *from = &rules->vars[officialEventVar(first)];
        for (int i = 0; i < from->count; i++) officialLearnVar(rules, second, from->values[i], 0);
        if (from->any) officialLearnVar(rules, second, 0, 1);
    } else if (!inEvent && OFFICIAL_WORD_IN(RITUAL, word)) {
        if (first >= 0 && first < OFFICIAL_EVENT_VARS) officialLearnVar(rules, first, second, second != 0);
    } else if (!inEvent && !strcmp(word, "selectterr") && first >= 0 && first < OFFICIAL_TERRAINS && !rules->terrains[first]) {
        rules->terrains[first] = 1;
        rules->changed = 1;
    }
}

static __attribute__((unused)) int officialVarAnswers(const char *word, int a, int b) {
    return strstr(word, "equal") ? a == b : strstr(word, "lesser") ? a < b : a > b;
}

static __attribute__((unused)) int officialTriggerNeverHolds(int wantsYes, const char *word, const char *rest, const OfficialEventRules *rules) {
    int first = officialLineNumber(rest, 0), second = officialLineNumber(rest, 1), third = officialLineNumber(rest, 2);
    if (!strcmp(word, "chance")) return wantsYes ? first <= 0 : first >= 100;
    if (!strncmp(word, "var", 3)) {
        int pair = !strncmp(word, "varvar", 6);
        const OfficialEventVar *a = &rules->vars[officialEventVar(first)], *b = pair ? &rules->vars[officialEventVar(second)] : NULL;
        if (a->any || (b && b->any)) return 0;
        for (int i = -1; i < a->count; i++) {
            int value = i < 0 ? 0 : a->values[i];
            for (int k = -1; k < (b && b != a ? b->count : 0); k++) {
                int other = !b ? second : b == a ? value : k < 0 ? 0 : b->values[k];
                if (officialVarAnswers(word, value, other) == wantsYes) return 0;
            }
        }
        return 1;
    }
    if (!wantsYes) return 0;
    int counted = (!strcmp(word, "minterrains") || !strcmp(word, "minunits")) && (strcmp(word, "minunits") ? first : second) > 0;
    int terrain = !strcmp(word, "terrain") ? first : !strncmp(word, "ownsloc", 7) || (counted && !strcmp(word, "minterrains")) ? second : -1;
    int plane = !strcmp(word, "plane") ? first : counted ? third : -1;
    return (terrain >= OFFICIAL_MOD_TERRAIN && terrain < OFFICIAL_TERRAINS && !rules->terrains[terrain]) || plane >= OFFICIAL_PLANES;
}

static __attribute__((unused)) int officialTriggersClash(const OfficialEventTrigger *a, const OfficialEventTrigger *b) {
    static const char *const ONE_NUMBER[] = {"season", "seasonleft", "player", "plane", "terrain"};
    static const char *const ONE_TEXT[] = {"class", "varequal", "squarename"};
    if (a->wantsYes && b->wantsYes) {
        const OfficialEventTrigger *ai = !strcmp(a->word, "aiplayer") ? a : b, *human = ai == a ? b : a;
        if (!strcmp(ai->word, "aiplayer") && !strcmp(human->word, "humanplayer")) return officialLineNumber(ai->rest, 0) == -2;
    }
    if (strcmp(a->word, b->word)) return 0;
    if (a->wantsYes != b->wantsYes) return !strcmp(a->rest, b->rest);
    if (!a->wantsYes) return 0;
    int first = officialLineNumber(a->rest, 0), other = officialLineNumber(b->rest, 0);
    if (OFFICIAL_WORD_IN(ONE_NUMBER, a->word))
        return first >= 0 && other >= 0 && first < 2000 && other < 2000 && first != other;
    return OFFICIAL_WORD_IN(ONE_TEXT, a->word) && first == other && strcmp(a->rest, b->rest);
}

static __attribute__((unused)) int officialNoteTrigger(OfficialEvent *event, int wantsYes, const char *word, const char *rest, const OfficialEventRules *rules) {
    int number = officialLineNumber(rest, 0);
    if (officialTriggerNeverHolds(wantsYes, word, rest, rules)) return 0;
    if (!strcmp(word, "chance")) return 1;
    if (!strcmp(word, "turnnbr") && wantsYes) {
        if (number > event->turnFrom) event->turnFrom = number;
        if (number < event->turnTo) event->turnTo = number;
    } else if (!strcmp(word, "minturnnbr")) {
        if (wantsYes && number > event->turnFrom) event->turnFrom = number;
        if (!wantsYes && number <= event->turnTo) event->turnTo = number > -1 ? number - 1 : -2;
    }
    if (event->turnFrom > event->turnTo || event->count >= OFFICIAL_EVENT_TRIGGERS) return 0;
    OfficialEventTrigger *trigger = &event->triggers[event->count];
    trigger->wantsYes = wantsYes;
    snprintf(trigger->word, sizeof trigger->word, "%.*s", (int)sizeof trigger->word - 1, word);
    snprintf(trigger->rest, sizeof trigger->rest, "%.*s", (int)sizeof trigger->rest - 1, rest);
    for (int i = 0; i < event->count; i++)
        if (officialTriggersClash(&event->triggers[i], trigger)) return 0;
    event->count++;
    return 1;
}

static __attribute__((unused)) void officialForgetTriggers(OfficialEvent *event, const char *word) {
    static const char *const SETTLED[] = {"turnnbr", "minturnnbr", "season", "seasonleft", "player", "class", "aiplayer", "humanplayer"};
    static const char *const PLACE[] = {"terrain", "plane", "squarename"};
    static const char *const MOVES[] = {"setloc", "randloc", "scatterloc", "targetunitloc", "ownsloctarg", "alterterrain", "namesquare"};
    static const char *const WRITES[] = {"setvar", "addvar", "copyvar"};
    int moves = OFFICIAL_WORD_IN(MOVES, word), writes = OFFICIAL_WORD_IN(WRITES, word), kept = 0;
    for (int i = 0; i < event->count; i++) {
        const char *known = event->triggers[i].word;
        int stays = OFFICIAL_WORD_IN(SETTLED, known) || (OFFICIAL_WORD_IN(PLACE, known) && !moves) || (!strncmp(known, "var", 3) && !writes);
        if (stays) event->triggers[kept++] = event->triggers[i];
    }
    event->count = kept;
}

static __attribute__((unused)) int officialModsMakeName(const OfficialModFiles *files, const char *name) {
    static char text[OFFICIAL_EVENT_LINE_MAX];
    char word[OFFICIAL_EVENT_WORD_MAX], made[OFFICIAL_EVENT_WORD_MAX];
    int found = 0;
    for (int i = 0; i < files->count && !found; i++) {
        FILE *f = fopen(files->paths[i], "rb");
        while (f && !found && fgets(text, sizeof text, f)) {
            const char *rest = officialFirstWord(officialCutModLine(text), word);
            if ((strncmp(word, "new", 3) && strcmp(word, "name")) || !strcmp(word, "newunits")) continue;
            officialQuotedText(rest, made, sizeof made);
            found = !strcmp(made, name);
        }
        if (f) fclose(f);
    }
    return found;
}

static __attribute__((unused)) int officialNamesExist(const char *word, const char *rest, OfficialEventRules *rules) {
    static const char *const NAMED[] = {"hasunit", "hasunithere", "hasitem", "hasitemhere", "class"};
    char name[OFFICIAL_EVENT_WORD_MAX];
    officialQuotedText(rest, name, sizeof name);
    if (!strcmp(word, "squarename")) return officialNameIsMade(rules, 's', name);
    if (!strncmp(word, "hascom", 6)) return officialNameIsMade(rules, 'c', name);
    int counted = (!strcmp(word, "minunits") || !strcmp(word, "minunitshere")) && officialLineNumber(rest, 1) > 0;
    if ((!OFFICIAL_WORD_IN(NAMED, word) && !counted) || !name[0]) return 1;
    for (int i = 0; i < rules->askedCount; i++)
        if (!strcmp(rules->asked[i].text, name)) return rules->asked[i].found;
    if (rules->askedCount >= OFFICIAL_ASKED_NAMES) return 0;
    int found = rules->gameHasText(rules->context, name) || officialModsMakeName(rules->files, name);
    snprintf(rules->asked[rules->askedCount].text, sizeof name, "%s", name);
    rules->asked[rules->askedCount++].found = found;
    return found;
}

static __attribute__((unused)) int officialReadEvents(const char *path, OfficialEventRules *rules, OfficialEventError *out) {
    static char text[OFFICIAL_EVENT_LINE_MAX];
    static OfficialEvent event;
    static OfficialEventTrigger named[OFFICIAL_EVENT_TRIGGERS];
    char word[OFFICIAL_EVENT_WORD_MAX];
    int line = 0, inEvent = 0, reading = 0, namedCount = 0, namesKnown = 0;
    if (out) out->line = 0;
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    while (!(out && out->line) && fgets(text, sizeof text, f)) {
        line++;
        const char *rest = officialFirstWord(officialCutModLine(text), word);
        int isTrigger = word[0] == '+' || word[0] == '-';
        const char *name = isTrigger ? word + 1 : word;
        if (!strcmp(word, "playerevent") || !strcmp(word, "squareevent")) {
            inEvent = reading = 1;
            namedCount = namesKnown = event.count = 0;
            event.turnFrom = -1;
            event.turnTo = 0x7fffffff;
        } else if (!strcmp(word, "endevent")) {
            inEvent = reading = 0;
        } else if (!inEvent) {
            if (!out) officialLearnLine(rules, 0, word, rest);
        } else if (!reading || !word[0]) {
            continue;
        } else if (isTrigger ? OFFICIAL_WORD_IN(GAME_EVENT_TRIGGERS, name) : OFFICIAL_WORD_IN(GAME_EVENT_ACTIONS, name)) {
            if (!isTrigger || !strcmp(name, "ownsloctarg")) officialForgetTriggers(&event, name);
            if (isTrigger) {
                reading = officialNoteTrigger(&event, word[0] == '+', name, rest, rules) && namedCount < OFFICIAL_EVENT_TRIGGERS;
                if (reading && word[0] == '+' && (strchr(rest, '"') || !strcmp(name, "squarename") || !strncmp(name, "hascom", 6))) {
                    snprintf(named[namedCount].word, sizeof named[0].word, "%.*s", (int)sizeof named[0].word - 1, name);
                    snprintf(named[namedCount++].rest, sizeof named[0].rest, "%.*s", (int)sizeof named[0].rest - 1, rest);
                }
            } else if (!out && OFFICIAL_WORD_IN(OFFICIAL_MAKING_ACTIONS, word)) {
                for (; rules->strict && namesKnown < namedCount && reading; namesKnown++) reading = officialNamesExist(named[namesKnown].word, named[namesKnown].rest, rules);
                if (reading) officialLearnLine(rules, 1, word, rest);
            }
        } else if (!out) {
            reading = 0;
        } else {
            for (int i = 0; i < namedCount && reading; i++) reading = officialNamesExist(named[i].word, named[i].rest, rules);
            if (!reading) continue;
            out->line = line;
            snprintf(out->message, sizeof out->message, isTrigger ? "No event trigger called: %s" : "No event command called: %s", name);
        }
    }
    fclose(f);
    return out && out->line;
}

static __attribute__((unused)) void officialLearnEvents(OfficialEventRules *rules) {
    rules->askedCount = 0;
    for (rules->strict = 0;; rules->strict = 1) {
        memset(rules->vars, 0, sizeof rules->vars);
        memset(rules->terrains, 0, sizeof rules->terrains);
        rules->madeCount = 0;
        rules->changed = 1;
        for (int pass = 0; rules->changed && pass < OFFICIAL_LEARN_PASSES; pass++) {
            rules->changed = 0;
            for (int i = 0; i < rules->files->count; i++) officialReadEvents(rules->files->paths[i], rules, NULL);
        }
        if (rules->strict) return;
        OfficialEventError error;
        int bad = 0;
        for (int i = 0; i < rules->files->count && !bad; i++) bad = officialReadEvents(rules->files->paths[i], rules, &error) > 0;
        if (!bad) return;
    }
}
