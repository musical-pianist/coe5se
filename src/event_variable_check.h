#pragma once

#define EVENT_VARIABLE_ROWS         3
#define EVENT_VARIABLE_PAIR_BYTES   18
#define EVENT_VARIABLE_NAME_BYTES   28
#define EVENT_VARIABLE_ROW_SIZE     160
#define EVENT_VARIABLE_REPORTS_MAX  200
#define EVENT_VARIABLE_FILE_MAX     128

enum {
    VARIABLE_SET = 1,
    VARIABLE_CHECKED = 2,
    VARIABLE_NEEDS_SETTING = 4,
    VARIABLE_IN_EVENT = 8,
    VARIABLE_IN_RITUAL = 16,
};
enum { REPORT_SHARED, REPORT_OUTSIDE_TABLE, REPORT_NEVER_SET, REPORT_NEVER_CHECKED };

typedef struct {
    char name[MOD_NAME_MAX];
    int index;
    int hasScript;
    int hasMap;
    unsigned int seen;
    int *requires, requireCount, requireCapacity;
} VariableMod;
typedef struct {
    int mod, number, line, uses;
    int lowest;
    int partner;
    unsigned long long block;
    char file[EVENT_VARIABLE_FILE_MAX];
} VariableUse;
typedef struct { int kind, number, used, use, other; } VariableReport;

static VariableMod *variableMods;
static int variableModCount, variableModCapacity;
static unsigned int variableSearch;
static VariableUse *variableUses;
static int variableUseCount, variableUseCapacity;
static VariableReport *variableReports;
static int variableReportCount, variableReportCapacity;
static int variableCheckFailed;
typedef struct { int open, mod, firstUse; unsigned long long hash; } VariableBlock;
static VariableBlock variableEvent, variableRitual;
static unsigned long long variableReportsLogged;

static unsigned long long hashVariableBytes(unsigned long long hash, const void *bytes, size_t size) {
    for (size_t i = 0; i < size; i++) hash = (hash ^ ((const unsigned char *)bytes)[i]) * 1099511628211ull;
    return hash;
}

static int variableModOf(const char *name, int index) {
    for (int i = 0; i < variableModCount; i++)
        if (!strcmp(variableMods[i].name, name)) {
            if (index >= 0) variableMods[i].index = index;
            return i;
        }
    if (!growList((void **)&variableMods, &variableModCapacity, variableModCount + 1, sizeof *variableMods)) {
        variableCheckFailed = 1;
        return -1;
    }
    VariableMod *m = &variableMods[variableModCount];
    memset(m, 0, sizeof *m);
    snprintf(m->name, sizeof m->name, "%s", name);
    m->index = index;
    return variableModCount++;
}

static void eventVariablesBeforePass(int level) {
    if (level != 2) return;
    for (int i = 0; i < variableModCount; i++) free(variableMods[i].requires);
    variableModCount = variableUseCount = variableReportCount = variableCheckFailed = 0;
    memset(&variableEvent, 0, sizeof variableEvent);
    memset(&variableRitual, 0, sizeof variableRitual);
}

static void variableFileNow(char *out, size_t size) {
    const char *file = (const char *)(gameBase + RVA_EVENT_FILE), *slash = strrchr(file, '/'), *back = strrchr(file, '\\');
    if (back > slash) slash = back;
    if (sidecar.including) file = sidecar.includeFile;
    else if (slash) file = slash + 1;
    snprintf(out, size, "%.*s", (int)size - 1, file);
}

static VariableUse *addVariableUse(int mod, int number, int uses) {
    if (mod < 0) return NULL;
    if (!growList((void **)&variableUses, &variableUseCapacity, variableUseCount + 1, sizeof *variableUses)) {
        variableCheckFailed = 1;
        return NULL;
    }
    VariableUse *u = &variableUses[variableUseCount++];
    *u = (VariableUse){.mod = mod, .number = number, .line = G32(RVA_MOD_LINE), .uses = uses, .partner = -1};
    variableFileNow(u->file, sizeof u->file);
    return u;
}

static void addVariableReport(int kind, int number, int used, int use, int other) {
    if (!growList((void **)&variableReports, &variableReportCapacity, variableReportCount + 1, sizeof *variableReports)) {
        variableCheckFailed = 1;
        return;
    }
    variableReports[variableReportCount++] = (VariableReport){kind, number, used, use, other};
}

static int heldEventVariable(int number) { return number < 0 ? 0 : number >= EVENT_VAR_COUNT ? EVENT_VAR_COUNT - 1 : number; }

static void noteEventVariable(int mod, int number, int uses, int partner) {
    int used = heldEventVariable(number);
    VariableUse *u = addVariableUse(mod, used, used == number ? uses | VARIABLE_IN_EVENT : uses & ~VARIABLE_NEEDS_SETTING);
    if (!u) return;
    u->partner = partner;
    if (used != number) addVariableReport(REPORT_OUTSIDE_TABLE, number, used, variableUseCount - 1, -1);
}

static int variableTriggerHoldsAtZero(const char *word, char sign, int value) {
    int holds = eventWordIs(word, "varequal") ? value == 0 : eventWordIs(word, "varlesser") ? 0 < value : 0 > value;
    return sign == '+' ? holds : !holds;
}

static void closeVariableBlock(VariableBlock *block) {
    int ritual = block == &variableRitual ? VARIABLE_IN_RITUAL : 0;
    for (int i = block->firstUse; block->open && i < variableUseCount; i++)
        if ((variableUses[i].uses & VARIABLE_IN_RITUAL) == ritual) variableUses[i].block = block->hash;
    block->open = 0;
}
static void openVariableBlock(VariableBlock *block, int mod) {
    closeVariableBlock(block);
    *block = (VariableBlock){.open = 1, .mod = mod, .firstUse = variableUseCount, .hash = 14695981039346656037ull};
}

static void noteEventVariableLine(const char *line, int level, const char *modFile) {
    if (level != 2 || !modFile[0]) return;
    int starts = eventWordIs(line, "playerevent") || eventWordIs(line, "squareevent");
    if (!starts && !variableEvent.open) return;
    int mod = variableModOf(modFile, -1);
    if (starts) openVariableBlock(&variableEvent, mod);
    else if (variableEvent.mod != mod) closeVariableBlock(&variableEvent);
    if (!variableEvent.open) return;
    variableEvent.hash = hashVariableBytes(variableEvent.hash, line, strlen(line) + 1);
    if (eventWordIs(line, "endevent")) {
        closeVariableBlock(&variableEvent);
        return;
    }
    int trigger = line[0] == '+' || line[0] == '-';
    const char *word = line + trigger;
    int first = terrainRecruitIntArg(line + strcspn(line, " \t"), 0), second = terrainRecruitIntArg(line + strcspn(line, " \t"), 1);
    if (!trigger && (eventWordIs(word, "setvar") || eventWordIs(word, "addvar"))) {
        noteEventVariable(mod, first, VARIABLE_SET, -1);
    } else if (!trigger && eventWordIs(word, "copyvar")) {
        noteEventVariable(mod, first, VARIABLE_CHECKED | VARIABLE_NEEDS_SETTING, -1);
        noteEventVariable(mod, second, VARIABLE_SET, -1);
    } else if (trigger && (eventWordIs(word, "varequal") || eventWordIs(word, "varlesser") || eventWordIs(word, "vargreater"))) {
        noteEventVariable(mod, first, VARIABLE_CHECKED | (variableTriggerHoldsAtZero(word, line[0], second) ? 0 : VARIABLE_NEEDS_SETTING), -1);
    } else if (trigger && (eventWordIs(word, "varvarequal") || eventWordIs(word, "varvarlesser") || eventWordIs(word, "varvargreater"))) {
        int uses = VARIABLE_CHECKED | (variableTriggerHoldsAtZero(word + 3, line[0], 0) ? 0 : VARIABLE_NEEDS_SETTING);
        noteEventVariable(mod, first, uses, heldEventVariable(second));
        noteEventVariable(mod, second, uses, heldEventVariable(first));
    }
}

static void noteRitualVariableLine(const char *line, int mod, int level) {
    if (level != 2 || mod < 0 || mod > G32(RVA_MOD_LAST_INDEX)) return;
    size_t len = strcspn(line, " \t");
    if (startsC5mBlock(line, len) || !variableRitual.open || variableRitual.mod != mod) openVariableBlock(&variableRitual, mod);
    variableRitual.hash = hashVariableBytes(variableRitual.hash, line, strlen(line) + 1);
    if (len == 7 && !strncmp(line, "mapfile", len)) {
        int from = variableModOf(modName(mod), mod);
        if (from >= 0) variableMods[from].hasMap = 1;
        return;
    }
    if (len == 8 && !strncmp(line, "requires", len)) {
        char name[MOD_NAME_MAX];
        const char *args = line + len + strspn(line + len, " \t");
        if (nextModArg(&args, name, sizeof name) <= 0) return;
        int target = variableModOf(name, -1), from = variableModOf(modName(mod), mod);
        if (from < 0 || target < 0) return;
        VariableMod *m = &variableMods[from];
        if (growList((void **)&m->requires, &m->requireCapacity, m->requireCount + 1, sizeof *m->requires)) m->requires[m->requireCount++] = target;
        else variableCheckFailed = 1;
        return;
    }
    static const struct { const char *word; int uses, lowest; } WORDS[] = {
        {"seteventvar", VARIABLE_SET, 0}, {"cleareventvar", VARIABLE_SET, 0}, {"addeventvar", VARIABLE_SET, 0}, {"subeventvar", VARIABLE_SET, 0},
        {"eventvarreq", VARIABLE_CHECKED | VARIABLE_NEEDS_SETTING, 1}, {"noeventvarreq", VARIABLE_CHECKED, 1},
    };
    for (size_t i = 0; i < sizeof WORDS / sizeof WORDS[0]; i++) {
        if (strlen(WORDS[i].word) != len || strncmp(line, WORDS[i].word, len)) continue;
        int number = terrainRecruitIntArg(line + len, 0), inside = number >= WORDS[i].lowest && number < EVENT_VAR_COUNT;
        VariableUse *u = addVariableUse(variableModOf(modName(mod), mod), number, inside ? WORDS[i].uses | VARIABLE_IN_RITUAL : 0);
        if (!u) return;
        u->lowest = WORDS[i].lowest;
        if (!inside) addVariableReport(REPORT_OUTSIDE_TABLE, number, -1, variableUseCount - 1, -1);
        return;
    }
}

static int searchVariableRequires(int from, int to) {
    VariableMod *m = &variableMods[from];
    if (m->seen == variableSearch) return 0;
    m->seen = variableSearch;
    for (int i = 0; i < m->requireCount; i++)
        if (m->requires[i] == to || searchVariableRequires(m->requires[i], to)) return 1;
    return 0;
}
static int variableModRequires(int from, int to) {
    variableSearch++;
    return searchVariableRequires(from, to);
}
static int variableModsLinked(int a, int b) { return a == b || variableModRequires(a, b) || variableModRequires(b, a); }

static int variableModHasUnseenUses(int mod) {
    for (int i = 0; i < variableModCount; i++)
        if ((variableMods[i].hasScript || variableMods[i].hasMap) && variableModsLinked(mod, i)) return 1;
    return 0;
}

static int compareVariableUses(const void *a, const void *b) {
    const VariableUse *x = &variableUses[*(const int *)a], *y = &variableUses[*(const int *)b];
    if (x->number != y->number) return x->number < y->number ? -1 : 1;
    if (x->mod != y->mod) return x->mod < y->mod ? -1 : 1;
    return *(const int *)a < *(const int *)b ? -1 : 1;
}

typedef struct { int mod, first, count, uses; } VariableGroup;

static int variableBlocksIn(const int *order, const VariableGroup *a, const VariableGroup *b) {
    for (int i = 0; i < a->count; i++) {
        int found = 0;
        for (int j = 0; j < b->count && !found; j++) found = variableUses[order[b->first + j]].block == variableUses[order[a->first + i]].block;
        if (!found) return 0;
    }
    return 1;
}

static int variableSharedOnPurpose(const int *order, const VariableGroup *groups, int count, int a, int b) {
    if (variableModsLinked(groups[a].mod, groups[b].mod)) return 1;
    for (int i = 0; i < count; i++)
        if (i != a && i != b && variableModRequires(groups[a].mod, groups[i].mod) && variableModRequires(groups[b].mod, groups[i].mod)) return 1;
    return variableBlocksIn(order, &groups[a], &groups[b]) || variableBlocksIn(order, &groups[b], &groups[a]);
}

static int variableUseWith(const int *order, const VariableGroup *g, int flags) {
    for (int i = 0; i < g->count; i++)
        if ((variableUses[order[g->first + i]].uses & flags) == flags) return order[g->first + i];
    return -1;
}

static void reportEventVariable(const int *order, const VariableGroup *groups, int count, int number) {
    int all = 0;
    for (int i = 0; i < count; i++) all |= groups[i].uses;
    const int both = VARIABLE_SET | VARIABLE_CHECKED;
    for (int a = 0; a < count; a++) {
        for (int b = a + 1; b < count; b++)
            if ((groups[a].uses & both) == both && (groups[b].uses & both) == both && !variableSharedOnPurpose(order, groups, count, a, b))
                addVariableReport(REPORT_SHARED, number, number, variableUseWith(order, &groups[a], VARIABLE_SET), variableUseWith(order, &groups[b], VARIABLE_SET));
        int checked = all & VARIABLE_SET ? -1 : variableUseWith(order, &groups[a], VARIABLE_NEEDS_SETTING);
        int set = all & VARIABLE_CHECKED ? -1 : variableUseWith(order, &groups[a], VARIABLE_SET | VARIABLE_IN_EVENT);
        if ((checked < 0 && set < 0) || variableModHasUnseenUses(groups[a].mod)) continue;
        if (checked >= 0) addVariableReport(REPORT_NEVER_SET, number, number, checked, -1);
        else addVariableReport(REPORT_NEVER_CHECKED, number, number, set, -1);
    }
}

static int compareVariableReports(const void *a, const void *b) {
    const VariableReport *x = a, *y = b;
    if (x->kind != y->kind) return x->kind - y->kind;
    if (x->number != y->number) return x->number < y->number ? -1 : 1;
    if (x->use != y->use) return x->use - y->use;
    return x->other - y->other;
}

static void clearComparedVariableNeeds(void) {
    for (int i = 0; i < variableUseCount; i++) {
        VariableUse *u = &variableUses[i];
        if (u->partner < 0 || !(u->uses & VARIABLE_NEEDS_SETTING)) continue;
        for (int j = 0; j < variableUseCount; j++)
            if (variableUses[j].number == u->partner && variableUses[j].uses & VARIABLE_SET) {
                u->uses &= ~VARIABLE_NEEDS_SETTING;
                break;
            }
    }
}

static int findEventVariableReports(void) {
    if (variableCheckFailed) return 0;
    int *order = malloc((size_t)(variableUseCount + 1) * sizeof *order);
    VariableGroup *groups = malloc((size_t)(variableModCount + 1) * sizeof *groups);
    if (!order || !groups) {
        free(order);
        free(groups);
        return 0;
    }
    clearComparedVariableNeeds();
    int count = 0;
    for (int i = 0; i < variableUseCount; i++)
        if (variableUses[i].uses) order[count++] = i;
    qsort(order, (size_t)count, sizeof *order, compareVariableUses);
    for (int i = 0; i < count;) {
        int number = variableUses[order[i]].number, groupCount = 0;
        for (; i < count && variableUses[order[i]].number == number; i++) {
            const VariableUse *u = &variableUses[order[i]];
            if (!groupCount || groups[groupCount - 1].mod != u->mod) groups[groupCount++] = (VariableGroup){u->mod, i, 0, 0};
            groups[groupCount - 1].count++;
            groups[groupCount - 1].uses |= u->uses;
        }
        reportEventVariable(order, groups, groupCount, number);
    }
    free(order);
    free(groups);
    if (variableReportCount) qsort(variableReports, (size_t)variableReportCount, sizeof *variableReports, compareVariableReports);
    return !variableCheckFailed;
}

static void logEventVariableReport(const VariableReport *r) {
    const VariableUse *u = &variableUses[r->use];
    const char *mod = variableMods[u->mod].name;
    if (r->kind == REPORT_SHARED) {
        const VariableUse *o = &variableUses[r->other];
        writeLogWarning("event_variable_reported", "reason=shared variable=%d mod=%s file=%s line=%d other_mod=%s other_file=%s other_line=%d", r->number,
                        mod, u->file, u->line, variableMods[o->mod].name, o->file, o->line);
    } else if (r->kind == REPORT_OUTSIDE_TABLE) {
        writeLogWarning("event_variable_reported", "reason=outside_table variable=%d mod=%s file=%s line=%d lowest=%d used=%d", r->number, mod, u->file, u->line, u->lowest, r->used);
    } else if (r->kind == REPORT_NEVER_SET) {
        writeLogWarning("event_variable_reported", "reason=never_set variable=%d mod=%s file=%s line=%d", r->number, mod, u->file, u->line);
    } else {
        writeLogWarning("event_variable_reported", "reason=never_checked variable=%d mod=%s file=%s line=%d", r->number, mod, u->file, u->line);
    }
}

static unsigned long long hashVariableUsePlace(unsigned long long hash, int use) {
    if (use < 0) return hash;
    hash = hashVariableBytes(hash, &variableUses[use].line, sizeof variableUses[use].line);
    return hashVariableBytes(hash, variableUses[use].file, strlen(variableUses[use].file) + 1);
}

static void eventVariablesAfterPass(int level) {
    if (level != 2) return;
    closeVariableBlock(&variableEvent);
    closeVariableBlock(&variableRitual);
    for (int i = 0; i < variableModCount; i++) {
        for (int m = 0; variableMods[i].index < 0 && m <= G32(RVA_MOD_LAST_INDEX); m++)
            if (modEnabled(m) && !strcmp(modName(m), variableMods[i].name)) variableMods[i].index = m;
        variableMods[i].hasScript = variableMods[i].index >= 0 && modHasScriptFile(variableMods[i].index);
    }
    if (!findEventVariableReports()) {
        variableReportCount = 0;
        writeLogWarning("event_variables_not_checked", "reason=out_of_memory");
        return;
    }
    unsigned long long hash = 14695981039346656037ull;
    for (int i = 0; i < variableModCount; i++) hash = hashVariableBytes(hash, variableMods[i].name, strlen(variableMods[i].name) + 1);
    for (int i = 0; i < variableUseCount; i++) hash = hashVariableBytes(hash, &variableUses[i].number, sizeof variableUses[i].number);
    for (int i = 0; i < variableReportCount; i++) {
        hash = hashVariableBytes(hash, &variableReports[i], sizeof variableReports[i]);
        hash = hashVariableUsePlace(hashVariableUsePlace(hash, variableReports[i].use), variableReports[i].other);
    }
    if (hash == variableReportsLogged) return;
    variableReportsLogged = hash;
    if (!variableUseCount) return;
    writeLog("event_variables_checked", "uses=%d reports=%d", variableUseCount, variableReportCount);
    for (int i = 0; i < variableReportCount && i < EVENT_VARIABLE_REPORTS_MAX; i++) logEventVariableReport(&variableReports[i]);
    if (variableReportCount > EVENT_VARIABLE_REPORTS_MAX)
        writeLogWarning("event_variable_reports_cut", "reason=too_many logged=%d left=%d", EVENT_VARIABLE_REPORTS_MAX, variableReportCount - EVENT_VARIABLE_REPORTS_MAX);
}

static const char *variableRowName(const char *name, size_t max, char *out, size_t size) {
    int whole = strlen(name) <= max;
    snprintf(out, size, "%.*s%s", (int)(whole ? max : textCutLength(name, max - 3)), name, whole ? "" : "...");
    return out;
}

static void eventVariableRow(const VariableReport *r, char *row, size_t size, char *tip, size_t tipSize) {
    const VariableUse *u = &variableUses[r->use];
    const char *mod = variableMods[u->mod].name;
    char name[EVENT_VARIABLE_NAME_BYTES + 1], other[EVENT_VARIABLE_NAME_BYTES + 1];
    if (r->kind == REPORT_SHARED) {
        const VariableUse *o = &variableUses[r->other];
        snprintf(row, size, "%d: set by %s and %s", r->number, variableRowName(mod, EVENT_VARIABLE_PAIR_BYTES, name, sizeof name),
                 variableRowName(variableMods[o->mod].name, EVENT_VARIABLE_PAIR_BYTES, other, sizeof other));
        snprintf(tip, tipSize, "%s, %s line %d.\n%s, %s line %d.", mod, u->file, u->line, variableMods[o->mod].name, o->file, o->line);
        return;
    }
    variableRowName(mod, EVENT_VARIABLE_NAME_BYTES, name, sizeof name);
    if (r->kind == REPORT_OUTSIDE_TABLE) snprintf(row, size, "%d: not %d to %d, %s", r->number, u->lowest, EVENT_VAR_COUNT - 1, name);
    else snprintf(row, size, "%d: %s, %s", r->number, r->kind == REPORT_NEVER_SET ? "never set" : "never checked", name);
    snprintf(tip, tipSize, "%s, %s line %d.", mod, u->file, u->line);
}

static void drawEventVariableReports(void) {
    if (!variableReportCount) return;
    sectionBegin();
    sectionHeader("Event variables");
    char row[EVENT_VARIABLE_ROW_SIZE], tip[1024];
    for (int i = 0; i < variableReportCount && i < EVENT_VARIABLE_ROWS; i++) {
        eventVariableRow(&variableReports[i], row, sizeof row, tip, sizeof tip);
        textButton(0, row);
        tooltip(tip);
    }
    if (variableReportCount > EVENT_VARIABLE_ROWS) {
        char more[LEFT_OUT_MORE_SIZE];
        snprintf(more, sizeof more, LEFT_OUT_MORE_FORMAT(LOG_SHOWN_PATH), variableReportCount - EVENT_VARIABLE_ROWS);
        textButton(0, more);
    }
    sectionEnd();
}
