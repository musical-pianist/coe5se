#pragma once

enum {
    CONTENT_MONSTER = RECORD_MONSTER,
    CONTENT_WEAPON = RECORD_WEAPON,
    CONTENT_ITEM = RECORD_ITEM,
    CONTENT_CLASS = RECORD_CLASS,
    CONTENT_TERRAIN = RECORD_TERRAIN,
    CONTENT_RITUAL = RECORD_RITUAL,
    CONTENT_CLASS_RECRUITS,
    CONTENT_CASTER_MAX_CAST,
    CONTENT_NOEXPLODE,
    CONTENT_WEAPON_TRAITS,
    CONTENT_MOVE_WORD,
    CONTENT_MIN_RANGE,
    CONTENT_CHAIN,
    CONTENT_KIND_COUNT
};

typedef struct {
    unsigned char kind;
    int index, offset, width;
    unsigned char *bytes, *old;
} ContentWrite;

static struct {
    ContentWrite *writes;
    int count, capacity, passCount;
} contentWrites;

static const char *setWeaponRuleTraits(int weapon, int rule, const char *traits, char *bad, size_t badSize);

static unsigned char *contentRecord(int kind, int index) {
    if (index < 0) return NULL;
    switch (kind) {
    case CONTENT_MONSTER: return monsterRecord(index);
    case CONTENT_WEAPON: return index < tableRecords(TABLE_WEAPON) ? tableAddress(TABLE_WEAPON) + (size_t)index * WEAPON_SIZE : NULL;
    case CONTENT_ITEM: return index < tableRecords(TABLE_ITEM) ? tableAddress(TABLE_ITEM) + (size_t)index * ITEM_SIZE : NULL;
    case CONTENT_CLASS: return index < tableRecords(TABLE_CLASS) ? tableAddress(TABLE_CLASS) + (size_t)index * CLASS_SIZE : NULL;
    case CONTENT_CLASS_RECRUITS:
        return index < tableRecords(TABLE_CLASS_RECRUITS) ? tableAddress(TABLE_CLASS_RECRUITS) + (size_t)index * CLASS_RECRUITS_SIZE : NULL;
    case CONTENT_TERRAIN: return index < TERRAIN_TABLE_MAX ? GAME_PTR(RVA_TERRAIN_TABLE) + (size_t)index * TERRAIN_SIZE : NULL;
    case CONTENT_RITUAL: return index < ritualSlotCount() ? gameBase + ritualTableRva() + (size_t)index * RITUAL_SIZE : NULL;
    default: return NULL;
    }
}

static int contentRecordSize(int kind) {
    switch (kind) {
    case CONTENT_MONSTER: return MONSTER_SIZE;
    case CONTENT_WEAPON: return WEAPON_SIZE;
    case CONTENT_ITEM: return ITEM_SIZE;
    case CONTENT_CLASS: return CLASS_SIZE;
    case CONTENT_CLASS_RECRUITS: return CLASS_RECRUITS_SIZE;
    case CONTENT_TERRAIN: return TERRAIN_SIZE;
    case CONTENT_RITUAL: return RITUAL_SIZE;
    default: return 0;
    }
}

static int weaponRuleTraitsText(int weapon, int rule, char *out, int size) {
    int n = 0;
    for (int i = 0; i < weaponTraits.count; i++) {
        const WeaponTraitRule *r = &weaponTraits.rules[i];
        if (r->weapon != weapon || r->rule != rule) continue;
        int len = (int)strlen(r->word);
        if (out && n + (n > 0) + len < size) {
            if (n) out[n] = ' ';
            memcpy(out + n + (n > 0), r->word, (size_t)len);
        }
        n += (n > 0) + len;
    }
    if (out && size > 0) out[n < size ? n : size - 1] = 0;
    return n;
}

static void noteTerrainRecordWritten(int terrain);

static const char *applyContentBytes(int kind, int index, int offset, const unsigned char *bytes, int width) {
    if (kind == CONTENT_CASTER_MAX_CAST) {
        if (index < 0 || index >= RITUAL_SLOT_CAP || offset || width != (int)sizeof(short)) return "bad_record";
        if (!ritualCasterMaxCasts && !(ritualCasterMaxCasts = calloc(RITUAL_SLOT_CAP, sizeof ritualCasterMaxCasts[0]))) return "out_of_memory";
        memcpy(&ritualCasterMaxCasts[index], bytes, sizeof(short));
        return NULL;
    }
    if (kind == CONTENT_NOEXPLODE) {
        if (index < 0 || index >= tableRecords(TABLE_WEAPON) || offset || width != 1) return "bad_record";
        if (bytes[0]) return addNoExplodeWeapon(index) ? NULL : "out_of_memory";
        if (index < noExplode.weaponCount) noExplode.weapons[index] = 0;
        return NULL;
    }
    if (kind == CONTENT_MOVE_WORD) {
        if (offset < 0 || offset >= MOVE_WORD_PLACE(MOVE_WORD_COUNT, 0) || width != 1 || bytes[0] > 1) return "bad_record";
        return setMoveWord(offset / 2, offset % 2, index, bytes[0]) ? NULL : index < 0 ? "bad_record" : "out_of_memory";
    }
    if (kind == CONTENT_MIN_RANGE) {
        if (offset || width != (int)sizeof(int)) return "bad_record";
        int squares;
        memcpy(&squares, bytes, sizeof squares);
        return setMinRange(index, squares) ? NULL : index < 0 || index >= tableRecords(TABLE_WEAPON) ? "bad_record" : "out_of_memory";
    }
    if (kind == CONTENT_CHAIN) {
        if (offset < 0 || offset % 4 || offset / 4 >= CHAIN_FIELD_COUNT || width != (int)sizeof(int)) return "bad_record";
        int value;
        memcpy(&value, bytes, sizeof value);
        if (!chainFieldInRange(offset / 4, value)) return "bad_record";
        return setChainField(index, offset / 4, value) ? NULL : index < 0 || index >= tableRecords(TABLE_WEAPON) ? "bad_record" : "out_of_memory";
    }
    if (kind == CONTENT_WEAPON_TRAITS) {
        if (index < 0 || index >= tableRecords(TABLE_WEAPON) || offset < 0 || offset >= WEAPON_RULE_COUNT || width < 1 || bytes[width - 1])
            return "bad_record";
        char bad[48];
        return setWeaponRuleTraits(index, offset, (const char *)bytes, bad, sizeof bad);
    }
    unsigned char *record = contentRecord(kind, index);
    if (!record || offset < 0 || width < 1 || offset > contentRecordSize(kind) - width) return "bad_record";
    memcpy(record + offset, bytes, (size_t)width);
    if (kind == CONTENT_TERRAIN) noteTerrainRecordWritten(index);
    if (kind == CONTENT_CLASS) memcpy(tableAddress(TABLE_CLASS_COPY) + (size_t)index * CLASS_SIZE + offset, bytes, (size_t)width);
    return NULL;
}

static void readContentBytes(int kind, int index, int offset, unsigned char *out, int width) {
    memset(out, 0, (size_t)width);
    if (kind == CONTENT_CASTER_MAX_CAST) {
        short n = (short)ritualCasterMaxCast(index);
        memcpy(out, &n, sizeof n < (size_t)width ? sizeof n : (size_t)width);
    } else if (kind == CONTENT_NOEXPLODE) {
        out[0] = index >= 0 && index < noExplode.weaponCount && noExplode.weapons[index];
    } else if (kind == CONTENT_MOVE_WORD) {
        out[0] = (unsigned char)moveWordOf(offset / 2, offset % 2, index);
    } else if (kind == CONTENT_MIN_RANGE) {
        int squares = minRangeOf(index);
        memcpy(out, &squares, sizeof squares < (size_t)width ? sizeof squares : (size_t)width);
    } else if (kind == CONTENT_CHAIN) {
        int value = chainFieldOf(index, offset / 4);
        memcpy(out, &value, sizeof value < (size_t)width ? sizeof value : (size_t)width);
    } else if (kind == CONTENT_WEAPON_TRAITS) {
        weaponRuleTraitsText(index, offset, (char *)out, width);
    } else {
        const unsigned char *record = contentRecord(kind, index);
        if (record && offset >= 0 && offset <= contentRecordSize(kind) - width) memcpy(out, record + offset, (size_t)width);
    }
}

// ---- What stands under an edit typed in the console ------------------------------------------------
#define CONTENT_STORED_MAX 10
typedef struct {
    int kind, index;
    unsigned char *record, *recruits, *stored[CONTENT_STORED_MAX];
    int widths[CONTENT_STORED_MAX];
} ContentState;

static int contentStoredPlace(int kind, int i, int *store, int *offset) {
    if (kind == CONTENT_WEAPON && i < CONTENT_STORED_MAX) {
        *store = i == 0 ? CONTENT_NOEXPLODE : i == 1 ? CONTENT_MIN_RANGE : i < 2 + CHAIN_FIELD_COUNT ? CONTENT_CHAIN : CONTENT_WEAPON_TRAITS;
        *offset = i < 2 ? 0 : i < 2 + CHAIN_FIELD_COUNT ? (i - 2) * 4 : i - 2 - CHAIN_FIELD_COUNT;
        return *store != CONTENT_WEAPON_TRAITS || *offset < WEAPON_RULE_COUNT;
    }
    if ((kind == CONTENT_MONSTER || kind == CONTENT_ITEM) && i < MOVE_WORD_COUNT) {
        *store = CONTENT_MOVE_WORD, *offset = MOVE_WORD_PLACE(i, kind == CONTENT_ITEM ? MOVE_WORD_ITEM : MOVE_WORD_MONSTER);
        return 1;
    }
    *store = CONTENT_CASTER_MAX_CAST, *offset = 0;
    return kind == CONTENT_RITUAL && i == 0;
}
_Static_assert(2 + CHAIN_FIELD_COUNT + WEAPON_RULE_COUNT <= CONTENT_STORED_MAX && MOVE_WORD_COUNT <= CONTENT_STORED_MAX, "a record's store places fit");

static int contentRecordKindOf(int kind, int offset) {
    if (kind <= CONTENT_RITUAL) return kind;
    if (kind == CONTENT_CLASS_RECRUITS) return CONTENT_CLASS;
    if (kind == CONTENT_CASTER_MAX_CAST) return CONTENT_RITUAL;
    if (kind == CONTENT_MOVE_WORD) return offset % 2 == MOVE_WORD_ITEM ? CONTENT_ITEM : CONTENT_MONSTER;
    return CONTENT_WEAPON;
}

static unsigned char *copyContentBytes(const unsigned char *bytes, int size) {
    unsigned char *copy = bytes ? malloc((size_t)size) : NULL;
    if (copy) memcpy(copy, bytes, (size_t)size);
    return copy;
}
static void freeContentState(ContentState *state) {
    free(state->record), free(state->recruits);
    for (int i = 0; i < CONTENT_STORED_MAX; i++) free(state->stored[i]);
    *state = (ContentState){.kind = -1};
}
static ContentState keepContentState(int kind, int index) {
    ContentState state = {.kind = kind, .index = index};
    if (kind < 0 || kind > CONTENT_RITUAL) return state;
    const unsigned char *record = contentRecord(kind, index), *recruits = kind == CONTENT_CLASS ? contentRecord(CONTENT_CLASS_RECRUITS, index) : NULL;
    int whole = (state.record = copyContentBytes(record, contentRecordSize(kind))) != NULL;
    if (recruits) whole &= (state.recruits = copyContentBytes(recruits, CLASS_RECRUITS_SIZE)) != NULL;
    for (int i = 0, store, offset; whole && contentStoredPlace(kind, i, &store, &offset); i++) {
        state.widths[i] = store == CONTENT_WEAPON_TRAITS ? weaponRuleTraitsText(index, offset, NULL, 0) + 1 : store == CONTENT_CASTER_MAX_CAST ? 2
                        : store == CONTENT_MIN_RANGE || store == CONTENT_CHAIN ? 4 : 1;
        if ((whole = (state.stored[i] = malloc((size_t)state.widths[i])) != NULL)) readContentBytes(store, index, offset, state.stored[i], state.widths[i]);
    }
    if (!whole) freeContentState(&state), state.kind = kind, state.index = index;
    return state;
}
static void putContentState(const ContentState *state) {
    if (!state->record) return;
    memcpy(contentRecord(state->kind, state->index), state->record, (size_t)contentRecordSize(state->kind));
    if (state->recruits) memcpy(contentRecord(CONTENT_CLASS_RECRUITS, state->index), state->recruits, CLASS_RECRUITS_SIZE);
    for (int i = 0, store, offset; contentStoredPlace(state->kind, i, &store, &offset); i++) {
        ContentState now = {0};
        now.widths[0] = store == CONTENT_WEAPON_TRAITS ? weaponRuleTraitsText(state->index, offset, NULL, 0) + 1 : state->widths[i];
        now.stored[0] = malloc((size_t)now.widths[0]);
        if (now.stored[0]) readContentBytes(store, state->index, offset, now.stored[0], now.widths[0]);
        if (!now.stored[0] || now.widths[0] != state->widths[i] || memcmp(now.stored[0], state->stored[i], (size_t)state->widths[i])) {
            const char *reason = applyContentBytes(store, state->index, offset, state->stored[i], state->widths[i]);
            if (reason) writeLogWarning("content_state_not_put_back", "reason=%s kind=%d index=%d offset=%d", reason, store, state->index, offset);
        }
        free(now.stored[0]);
    }
}
static int contentStateChanged(const ContentState *state) {
    if (!state->record) return 0;
    ContentState now = keepContentState(state->kind, state->index);
    int changed = !now.record || memcmp(now.record, state->record, (size_t)contentRecordSize(state->kind)) ||
                  (state->recruits && memcmp(now.recruits, state->recruits, CLASS_RECRUITS_SIZE));
    for (int i = 0; !changed && i < CONTENT_STORED_MAX; i++)
        changed = now.widths[i] != state->widths[i] || (state->widths[i] && memcmp(now.stored[i], state->stored[i], (size_t)state->widths[i]));
    freeContentState(&now);
    return changed;
}

typedef struct { ContentState state; int made; } ContentUnder;
static struct { ContentUnder *records; int count, capacity; } contentUnder;
static int contentWriteUnlisted;
static int contentUnlistedWrites;

static ContentUnder *contentUnderOf(int kind, int index) {
    for (int i = 0; i < contentUnder.count; i++)
        if (contentUnder.records[i].state.kind == kind && contentUnder.records[i].state.index == index) return &contentUnder.records[i];
    return NULL;
}

static ContentUnder *keepContentUnder(int kind, int index) {
    ContentUnder *held = contentUnderOf(kind, index);
    if (held) return held;
    ContentState state = keepContentState(kind, index);
    if (!state.record || !growList((void **)&contentUnder.records, &contentUnder.capacity, contentUnder.count + 1, sizeof contentUnder.records[0])) {
        freeContentState(&state);
        return NULL;
    }
    contentUnder.records[contentUnder.count] = (ContentUnder){state, 0};
    return &contentUnder.records[contentUnder.count++];
}
static void forgetContentUnder(void) {
    for (int i = 0; i < contentUnder.count; i++) freeContentState(&contentUnder.records[i].state);
    contentUnder.count = 0;
}

static const char *writeContent(int kind, int index, int offset, const void *bytes, int width) {
    int oldWidth = kind == CONTENT_WEAPON_TRAITS ? weaponRuleTraitsText(index, offset, NULL, 0) + 1 : width;
    int size = oldWidth > width ? oldWidth : width;
    if (kind < 0 || kind >= CONTENT_KIND_COUNT || width < 1) return "bad_record";
    if (contentWriteUnlisted) {
        const char *reason = applyContentBytes(kind, index, offset, bytes, width);
        contentUnlistedWrites += !reason;
        if (!reason) noteWallWordWrite(kind, index, offset, bytes, width);
        return reason;
    }
    if (contentWrites.count == contentWrites.capacity) {
        int capacity = contentWrites.capacity ? contentWrites.capacity * 2 : 64;
        ContentWrite *grown = realloc(contentWrites.writes, (size_t)capacity * sizeof *grown);
        if (!grown) return "out_of_memory";
        contentWrites.writes = grown;
        contentWrites.capacity = capacity;
    }
    unsigned char *both = calloc(2, (size_t)size);
    if (!both) return "out_of_memory";
    memcpy(both, bytes, (size_t)width);
    readContentBytes(kind, index, offset, both + size, size);
    const char *reason = applyContentBytes(kind, index, offset, both, kind == CONTENT_WEAPON_TRAITS ? size : width);
    if (reason) {
        free(both);
        return reason;
    }
    contentWrites.writes[contentWrites.count++] = (ContentWrite){(unsigned char)kind, index, offset, size, both, both + size};
    noteWallWordWrite(kind, index, offset, bytes, width);
    return NULL;
}

// ---- Which mod made a monster ------------------------------------------------------------------
static short monsterMadeBy[MONSTER_RECORDS_MOVED];

static void noteMonsterMade(int mod) {
    int monster = G32(RVA_MONSTER_CURRENT);
    if (monster >= 0 && monster < MONSTER_RECORDS_MOVED) monsterMadeBy[monster] = (short)(mod + 1);
}

static const char *monsterMadeByName(int monster) {
    int maker = monster >= 0 && monster < MONSTER_RECORDS_MOVED ? monsterMadeBy[monster] - 1 : -1;
    return maker < 0 || maker > G32(RVA_MOD_LAST_INDEX) ? NULL : modName(maker);
}

static void contentWritesBeforePass(int level) {
    if (level != 2) return;
    for (int i = 0; i < contentWrites.count; i++) free(contentWrites.writes[i].bytes);
    contentWrites.count = contentWrites.passCount = 0;
    forgetContentUnder();
    memset(monsterMadeBy, 0, sizeof monsterMadeBy);
}
