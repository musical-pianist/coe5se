#pragma once

#define RITUAL_FX_RANDOM_EQUIP        1093
#define RITUAL_FX_RANDOM_EQUIP_VALUE  1
#define RANDOMEQUIP_WORD              "randomequip"
#define RITUAL_STRING_PICK            '|'
#define RITUAL_FX_MAKE_ITEM           1033
#define RANDARTIFACT_WORD             "randartifact"
#define ITEMGROUPONLY_WORD            "itemgrouponly"
#define ITEM_GROUP_MASK_MAX           31
#define ITEM_GROUP_ONLY               32
#define ITEM_GROUP_NONE               64
#define ITEM_RARITY_PICKED_MAX 2

static const struct {
    const char *name;
    int bit;
} ITEM_GROUP_NAMES[] = {{"fire", 1}, {"water", 2}, {"air", 4}, {"earth", 8}, {"books", 16}};

typedef struct {
    int record, line;
    char mod[64];
} RandomEquipLine;

static RandomEquipLine *randomEquipLines;
static int randomEquipLineCount, randomEquipLineCapacity;

static unsigned char *ritualWordRecord(int record) {
    return gameBase + ritualTableRva() + (size_t)record * RITUAL_SIZE;
}

static long long *ritualWordEffect(unsigned char *record, int slot) {
    return (long long *)(record + RITUAL_FX + (size_t)slot * RITUAL_FX_SIZE);
}

static int addRitualWordEffect(int record, int id, long long value) {
    unsigned char *r = ritualWordRecord(record);
    for (int s = 0; s < RITUAL_FX_MAX; s++) {
        long long *fx = ritualWordEffect(r, s);
        if (fx[0]) continue;
        fx[0] = id;
        fx[1] = value;
        if (s + 1 < RITUAL_FX_MAX) ritualWordEffect(r, s + 1)[0] = 0;
        return 1;
    }
    return 0;
}

static int dropRitualWordEffect(int record, int id) {
    unsigned char *r = ritualWordRecord(record);
    int kept = 0, dropped = 0;
    for (int s = 0; s < RITUAL_FX_MAX; s++) {
        long long *fx = ritualWordEffect(r, s);
        if (!fx[0]) break;
        if (fx[0] == id) {
            dropped++;
            continue;
        }
        if (kept != s) memcpy(ritualWordEffect(r, kept), fx, RITUAL_FX_SIZE);
        kept++;
    }
    for (int s = kept; s < kept + dropped && s < RITUAL_FX_MAX; s++) memset(ritualWordEffect(r, s), 0, RITUAL_FX_SIZE);
    return dropped;
}

static const char *randomEquipProblem(int record, int *at) {
    const char *strings = (const char *)ritualWordRecord(record) + RITUAL_STRINGS;
    int picks = 0, firstOther = -1;
    *at = -1;
    for (int i = 0; i < RITUAL_STRINGS_MAX; i++) {
        const char *s = strings + (size_t)i * RITUAL_STRING_SIZE;
        int pick = s[0] == RITUAL_STRING_PICK && s[1];
        if (!pick) {
            if (firstOther < 0) firstOther = i;
            continue;
        }
        if (firstOther >= 0) {
            *at = firstOther;
            return "pick_lines_not_first";
        }
        picks++;
    }
    return picks ? NULL : "no_pick_lines";
}

static void randomequipLine(const char *args, int mod, int level) {
    if (level != 2) return;
    const char *p = args;
    skipSpaces(&p);
    if (!isLineEnd(p)) {
        refuseC5mLine(RANDOMEQUIP_WORD, spellModName(mod), "bad_value", "line=%d text=%.40s", G32(RVA_MOD_LINE), args);
        return;
    }
    int record = G32(RVA_RITUAL_CURRENT);
    if (record < 0 || record >= ritualSlotCount()) {
        refuseC5mLine(RANDOMEQUIP_WORD, spellModName(mod), "no_ritual", "line=%d", G32(RVA_MOD_LINE));
        return;
    }
    if (!growList((void **)&randomEquipLines, &randomEquipLineCapacity, randomEquipLineCount + 1, sizeof randomEquipLines[0])) {
        refuseC5mLine(RANDOMEQUIP_WORD, spellModName(mod), "out_of_memory", "line=%d", G32(RVA_MOD_LINE));
        return;
    }
    if (!addRitualWordEffect(record, RITUAL_FX_RANDOM_EQUIP, RITUAL_FX_RANDOM_EQUIP_VALUE)) {
        refuseC5mLine(RANDOMEQUIP_WORD, spellModName(mod), "too_many_effects", "line=%d ritual=%.48s max=%d", G32(RVA_MOD_LINE),
                      (const char *)ritualWordRecord(record), RITUAL_FX_MAX);
        return;
    }
    RandomEquipLine *e = &randomEquipLines[randomEquipLineCount++];
    e->record = record;
    e->line = G32(RVA_MOD_LINE);
    snprintf(e->mod, sizeof e->mod, "%s", spellModName(mod));
}

static int copyRandomEquipLines(int source, int target) {
    int count = randomEquipLineCount;
    for (int i = 0; i < count; i++) {
        if (randomEquipLines[i].record != source) continue;
        if (!growList((void **)&randomEquipLines, &randomEquipLineCapacity, randomEquipLineCount + 1, sizeof randomEquipLines[0])) return 0;
        randomEquipLines[randomEquipLineCount] = randomEquipLines[i];
        randomEquipLines[randomEquipLineCount++].record = target;
    }
    return 1;
}

static int readItemGroupName(const char **p, long long *out) {
    size_t len = strcspn(*p, " \t\r\n");
    for (size_t i = 0; i < sizeof ITEM_GROUP_NAMES / sizeof ITEM_GROUP_NAMES[0]; i++) {
        if (strlen(ITEM_GROUP_NAMES[i].name) != len || strncmp(ITEM_GROUP_NAMES[i].name, *p, len)) continue;
        *out = ITEM_GROUP_NAMES[i].bit;
        *p += len;
        return 1;
    }
    return 0;
}

static int readItemGroups(const char *p, long long *out) {
    skipSpaces(&p);
    if (!readItemGroupName(&p, out) && !readSpellNumber(&p, out)) return 0;
    skipSpaces(&p);
    return isLineEnd(p) && *out >= 0 && *out <= ITEM_GROUP_MASK_MAX;
}

static void randartifactLine(const char *args, int mod, int level) {
    if (level != 2) return;
    const char *p = args;
    long long groups = 0;
    skipSpaces(&p);
    if (!isLineEnd(p) && !readItemGroups(p, &groups)) {
        refuseC5mLine(RANDARTIFACT_WORD, spellModName(mod), "bad_value", "line=%d text=%.40s min=0 max=%d", G32(RVA_MOD_LINE), args,
                      ITEM_GROUP_MASK_MAX);
        return;
    }
    int record = G32(RVA_RITUAL_CURRENT);
    if (record < 0 || record >= ritualSlotCount()) {
        refuseC5mLine(RANDARTIFACT_WORD, spellModName(mod), "no_ritual", "line=%d", G32(RVA_MOD_LINE));
        return;
    }
    if (!addRitualWordEffect(record, RITUAL_FX_MAKE_ITEM, groups))
        refuseC5mLine(RANDARTIFACT_WORD, spellModName(mod), "too_many_effects", "line=%d ritual=%.48s max=%d", G32(RVA_MOD_LINE),
                      (const char *)ritualWordRecord(record), RITUAL_FX_MAX);
}

// ---- itemgrouponly and itemgroup ----------------------------------------------------------------------------------

static int itemGroupOnlyUsed;

static void itemGroupOnlyLine(const char *args, int mod, int level) {
    if (level != 2) return;
    const char *p = args;
    skipSpaces(&p);
    if (!isLineEnd(p)) {
        refuseC5mLine(ITEMGROUPONLY_WORD, spellModName(mod), "bad_value", "line=%d text=%.40s", G32(RVA_MOD_LINE), args);
        return;
    }
    int record = G32(RVA_RITUAL_CURRENT), found = 0;
    if (record < 0 || record >= ritualSlotCount()) {
        refuseC5mLine(ITEMGROUPONLY_WORD, spellModName(mod), "no_ritual", "line=%d", G32(RVA_MOD_LINE));
        return;
    }
    for (int s = 0; s < RITUAL_FX_MAX; s++) {
        long long *fx = ritualWordEffect(ritualWordRecord(record), s);
        if (!fx[0]) break;
        if (fx[0] != RITUAL_FX_MAKE_ITEM) continue;
        fx[1] |= ITEM_GROUP_ONLY;
        found = 1;
    }
    if (!found) {
        refuseC5mLine(ITEMGROUPONLY_WORD, spellModName(mod), "no_effect", "line=%d ritual=%.48s needs=%s", G32(RVA_MOD_LINE),
                      (const char *)ritualWordRecord(record), RANDARTIFACT_WORD);
        return;
    }
    itemGroupOnlyUsed = 1;
}

static unsigned long long itemGroupsOf(int item) {
    unsigned long long mask;
    memcpy(&mask, tableAddress(TABLE_ITEM) + (size_t)item * ITEM_SIZE + ITEM_GROUP_MASK, sizeof mask);
    if (mask & ITEM_GROUP_NONE) return 0;
    return mask & ~(unsigned long long)ITEM_GROUP_ONLY;
}

static int itemGroupLine(int item, const char *word, const char *args, int mod) {
    long long groups;
    if (!readItemGroups(args, &groups)) {
        refuseC5mLine(word, spellModName(mod), "bad_value", "line=%d text=%.40s min=0 max=%d", G32(RVA_MOD_LINE), args, ITEM_GROUP_MASK_MAX);
        return 1;
    }
    unsigned long long mask = groups ? itemGroupsOf(item) | (unsigned long long)groups : 0;
    memcpy(tableAddress(TABLE_ITEM) + (size_t)item * ITEM_SIZE + ITEM_GROUP_MASK, &mask, sizeof mask);
    writeLog("item_word_added", "word=%s value=%lld groups=%llu item=%d mod=%d", word, groups, mask, item, mod);
    return 1;
}

static void markItemGroups(void) {
    int items = 0, grouped = 0, last = G32(RVA_ITEM_COUNT);
    for (; items <= last && items < tableRecords(TABLE_ITEM); items++) {
        unsigned long long groups = itemGroupsOf(items);
        groups = groups ? groups | ITEM_GROUP_ONLY : ITEM_GROUP_MASK_MAX | ITEM_GROUP_NONE;
        grouped += (groups & ITEM_GROUP_ONLY) != 0;
        writeContentItemMark(items, ITEM_GROUP_MASK, &groups, sizeof groups);
    }
    writeLog("item_groups_marked", "items=%d in_group=%d", items, grouped);
}

static int itemGroupHasItem(unsigned long long value) {
    for (int i = 0, last = G32(RVA_ITEM_COUNT); i <= last && i < tableRecords(TABLE_ITEM); i++) {
        const unsigned char *item = tableAddress(TABLE_ITEM) + (size_t)i * ITEM_SIZE;
        unsigned long long mask;
        memcpy(&mask, item + ITEM_GROUP_MASK, sizeof mask);
        if (*item && *(const short *)(item + ITEM_RARITY) <= ITEM_RARITY_PICKED_MAX && (mask & value) == value) return 1;
    }
    return 0;
}

static void reportEmptyItemGroups(void) {
    for (int r = 0, last = G32(RVA_RITUAL_COUNT); r <= last && r < ritualSlotCount(); r++)
        for (int s = 0; s < RITUAL_FX_MAX; s++) {
            const long long *fx = ritualWordEffect(ritualWordRecord(r), s);
            if (!fx[0]) break;
            if (fx[0] != RITUAL_FX_MAKE_ITEM || !(fx[1] & ITEM_GROUP_ONLY) || itemGroupHasItem((unsigned long long)fx[1])) continue;
            writeLogWarning("item_group_empty", "reason=no_item_fits ritual=%.48s record=%d groups=%d",
                            (const char *)ritualWordRecord(r), r, (int)(fx[1] & ITEM_GROUP_MASK_MAX));
        }
}

static void ritualWordsAfterPass(int level) {
    if (level != 2) return;
    for (int i = 0; i < randomEquipLineCount; i++) {
        const RandomEquipLine *e = &randomEquipLines[i];
        int at;
        const char *problem = randomEquipProblem(e->record, &at);
        if (!problem) continue;
        if (!dropRitualWordEffect(e->record, RITUAL_FX_RANDOM_EQUIP)) continue;
        const char *name = (const char *)ritualWordRecord(e->record);
        if (at >= 0)
            refuseC5mLine(RANDOMEQUIP_WORD, e->mod, problem, "line=%d ritual=%.48s string=%d text=%.60s", e->line, name, at + 1,
                          name + RITUAL_STRINGS + (size_t)at * RITUAL_STRING_SIZE);
        else refuseC5mLine(RANDOMEQUIP_WORD, e->mod, problem, "line=%d ritual=%.48s", e->line, name);
    }
    randomEquipLineCount = 0;
    if (itemGroupOnlyUsed) markItemGroups(), reportEmptyItemGroups();
    itemGroupOnlyUsed = 0;
}

static void ritualWordsInit(void) {
    int words = apiAddModCommand("randomequip", randomequipLine) + apiAddModCommand("randartifact", randartifactLine) +
                apiAddModCommand("itemgrouponly", itemGroupOnlyLine);
    writeResultLog(words == 3, "ritual_words_installed", "words=%d of 3", words);
}
