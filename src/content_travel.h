#pragma once

#define CONTENT_WRITES_VERSION     1
#define CONTENT_WRITES_RULES       2
#define CONTENT_WRITE_WIDTH_MAX    4096
#define FNV_OFFSET_64              0xcbf29ce484222325ull
#define FNV_PRIME_64               0x100000001b3ull

// ---- The pass window, and MODS_READ ---------------------------------------------------------------
static int contentPassDepth;

static int contentModsReading(void) { return contentPassDepth > 0; }

static void modsReadAsGame(void) {}

static void beginContentPass(void) { contentPassDepth++; }

static void endContentPass(void) {
    if (contentPassDepth <= 0) return;
    if (contentPassDepth == 1 && startupFinished) ((void (*)(void))siteEntry(SITE_MODS_READ, (void *)modsReadAsGame))();
    if (--contentPassDepth == 0) contentWrites.passCount = contentWrites.count;
}

// ---- The mods' fingerprint ------------------------------------------------------------------------
static u64 fnvAdd(u64 hash, const void *data, size_t size) {
    const unsigned char *p = data;
    for (size_t i = 0; i < size; i++) hash = (hash ^ p[i]) * FNV_PRIME_64;
    return hash;
}

static u64 contentModsFingerprint(void) {
    u64 hash = FNV_OFFSET_64;
    for (int m = 0; m <= G32(RVA_MOD_LAST_INDEX); m++) {
        if (fileLeavesModOut(m)) continue;
        const ModContentNote *note = findModContentNote(modName(m));
        if (note && note->contentFree) continue;
        u64 content = note && note->hashed ? note->hash : 0;
        hash = fnvAdd(hash, modName(m), strlen(modName(m)) + 1);
        hash = fnvAdd(hash, &content, sizeof content);
    }
    return hash;
}

// ---- Writing: CWRT --------------------------------------------------------------------------------
static int contentWriteKeyOrder(const ContentWrite *a, const ContentWrite *b) {
    int ownStore = a->kind == CONTENT_CASTER_MAX_CAST || a->kind == CONTENT_NOEXPLODE || a->kind == CONTENT_WEAPON_TRAITS ||
                   a->kind == CONTENT_MOVE_WORD || a->kind == CONTENT_MIN_RANGE || a->kind == CONTENT_CHAIN;
    if (a->kind != b->kind) return a->kind < b->kind ? -1 : 1;
    if (a->index != b->index) return a->index < b->index ? -1 : 1;
    if (a->offset != b->offset) return a->offset < b->offset ? -1 : 1;
    if (!ownStore && a->width != b->width) return a->width < b->width ? -1 : 1;
    return 0;
}
static int compareContentWriteAt(const void *x, const void *y) {
    int a = *(const int *)x, b = *(const int *)y;
    int order = contentWriteKeyOrder(&contentWrites.writes[a], &contentWrites.writes[b]);
    return order ? order : (a > b) - (a < b);
}

static int contentWritesChunkEntries;

// ---- An ornearby line's terrains ------------------------------------------------------------------
static const int *terrainRuleCodes(int code, int *single, int *count);
static int terrainRuleOf(const int *codes, int count);
#define RITUAL_FX_BYTES (RITUAL_FX_MAX * RITUAL_FX_SIZE)

static int isEffectListWrite(int kind, int offset, int width) { return kind == CONTENT_RITUAL && offset == RITUAL_FX && width == RITUAL_FX_BYTES; }

static int listedEffect(const unsigned char *list, int slot, long long *value) {
    int id;
    memcpy(&id, list + (size_t)slot * RITUAL_FX_SIZE, sizeof id);
    memcpy(value, list + (size_t)slot * RITUAL_FX_SIZE + RITUAL_FX_VALUE, sizeof *value);
    return id;
}

static int takeListedRules(unsigned char *list, int entry, SaveBuffer *rules) {
    int taken = 0, single, count;
    for (int s = 0; s < RITUAL_FX_MAX; s++) {
        long long value, none = RITUAL_TERRAIN_NONE;
        if (!isNearbyEffect(listedEffect(list, s, &value)) || !isTerrainRuleNumber(value)) continue;
        memcpy(list + (size_t)s * RITUAL_FX_SIZE + RITUAL_FX_VALUE, &none, sizeof none);
        if (!isTerrainRule(value)) continue;
        const int *codes = terrainRuleCodes((int)value, &single, &count);
        saveBufferInt(rules, entry), saveBufferInt(rules, s), saveBufferInt(rules, count);
        for (int i = 0; i < count; i++) saveBufferInt(rules, codes[i]);
        taken++;
    }
    return taken;
}

static void addContentWritesChunk(SaveList *list) {
    contentWritesChunkEntries = 0;
    if (saveTailPlayer >= 0 || netRoleNow() == NET_ROLE_OFFICIAL) return;
    int first = contentWrites.passCount, n = contentWrites.count - first;
    if (n <= 0) return;
    int *order = malloc((size_t)n * sizeof *order);
    unsigned char *kept = calloc((size_t)n, 1);
    if (!order || !kept) {
        free(order), free(kept);
        writeLogError("content_writes_dropped", "file=save reason=out_of_memory entries=%d", n);
        return;
    }
    for (int i = 0; i < n; i++) order[i] = first + i;
    qsort(order, (size_t)n, sizeof *order, compareContentWriteAt);
    for (int i = 0; i < n; i++)
        if (i == n - 1 || contentWriteKeyOrder(&contentWrites.writes[order[i]], &contentWrites.writes[order[i + 1]]))
            kept[order[i] - first] = 1;
    free(order);
    SaveBuffer chunk = {0}, entries = {0}, rules = {0};
    u64 mods = contentModsFingerprint();
    int count = 0, ruleCount = 0;
    for (int i = 0; i < n; i++) {
        if (!kept[i]) continue;
        const ContentWrite *w = &contentWrites.writes[first + i];
        unsigned char effects[RITUAL_FX_BYTES];
        const unsigned char *bytes = w->bytes;
        if (isEffectListWrite(w->kind, w->offset, w->width)) {
            memcpy(effects, w->bytes, sizeof effects);
            ruleCount += takeListedRules(effects, count, &rules);
            bytes = effects;
        }
        saveBufferInt(&entries, w->kind);
        saveBufferInt(&entries, w->index);
        saveBufferInt(&entries, w->offset);
        saveBufferInt(&entries, w->width);
        saveBufferAdd(&entries, bytes, (size_t)w->width);
        count++;
    }
    free(kept);
    saveBufferInt(&chunk, ruleCount ? CONTENT_WRITES_RULES : CONTENT_WRITES_VERSION);
    saveBufferInt(&chunk, (int)(mods & 0xffffffffu));
    saveBufferInt(&chunk, (int)(mods >> 32));
    saveBufferInt(&chunk, count);
    saveBufferAdd(&chunk, entries.bytes, entries.size);
    if (ruleCount) {
        saveBufferInt(&chunk, ruleCount);
        saveBufferAdd(&chunk, rules.bytes, rules.size);
    }
    chunk.failed |= entries.failed | rules.failed;
    free(entries.bytes), free(rules.bytes);
    if (!chunk.failed) contentWritesChunkEntries = count;
    writeLog("content_writes_written", "entries=%d listed=%d bytes=%zu", count, n, chunk.size);
    saveListAdd(list, SAVE_TAG_CWRT, &chunk);
}

// ---- Reading --------------------------------------------------------------------------------------
static int undoPlayContentWrites(void) {
    int undone = 0;
    for (int i = contentWrites.count - 1; i >= contentWrites.passCount && i >= 0; i--) {
        ContentWrite *w = &contentWrites.writes[i];
        const char *reason = applyContentBytes(w->kind, w->index, w->offset, w->old, w->width);
        if (reason) writeLogWarning("content_write_not_undone", "reason=%s kind=%d index=%d offset=%d", reason, w->kind, w->index, w->offset);
        else undone++;
        free(w->bytes);
    }
    if (contentWrites.count > contentWrites.passCount) contentWrites.count = contentWrites.passCount;
    if (undone) noteWallWordWritesUndone();
    return undone;
}

typedef struct { int kind, index, offset, width; const unsigned char *bytes; } ContentWriteRead;

typedef struct { int entry, slot, count; const unsigned char *codes; } ContentRuleRead;

static const char *readContentRules(SaveCursor *c, const ContentWriteRead *entries, int entryCount, ContentRuleRead **out, int *count) {
    int n = saveCursorInt(c);
    if (c->failed || n < 1 || n > (c->end - c->at) / 16) return "bad_chunk";
    ContentRuleRead *r = malloc((size_t)n * sizeof *r);
    if (!r) return "out_of_memory";
    for (int i = 0; i < n; i++) {
        long long value;
        r[i].entry = saveCursorInt(c), r[i].slot = saveCursorInt(c), r[i].count = saveCursorInt(c);
        int isWhole = !c->failed && r[i].entry >= 0 && r[i].entry < entryCount && r[i].slot >= 0 && r[i].slot < RITUAL_FX_MAX && r[i].count > 0 &&
                      r[i].count <= (c->end - c->at) / 4 && isEffectListWrite(entries[r[i].entry].kind, entries[r[i].entry].offset, entries[r[i].entry].width) &&
                      isNearbyEffect(listedEffect(entries[r[i].entry].bytes, r[i].slot, &value));
        r[i].codes = c->at;
        for (int k = 0; isWhole && k < r[i].count; k++) {
            int code = saveCursorInt(c);
            isWhole = code != -1 && !isTerrainRuleNumber(code);
        }
        if (isWhole) continue;
        free(r);
        return "bad_chunk";
    }
    *out = r, *count = n;
    return NULL;
}

static int putListedRules(const ContentWriteRead *e, int entry, const ContentRuleRead *rules, int ruleCount, unsigned char *list) {
    memcpy(list, e->bytes, RITUAL_FX_BYTES);
    for (int i = 0; i < ruleCount; i++) {
        if (rules[i].entry != entry) continue;
        int *codes = malloc((size_t)rules[i].count * sizeof *codes);
        if (!codes) return 0;
        memcpy(codes, rules[i].codes, (size_t)rules[i].count * sizeof *codes);
        long long number = terrainRuleOf(codes, rules[i].count);
        free(codes);
        if (!number) return 0;
        memcpy(list + (size_t)rules[i].slot * RITUAL_FX_SIZE + RITUAL_FX_VALUE, &number, sizeof number);
    }
    return 1;
}

static const char *readContentWritesPayload(const SaveChunk *chunk, u64 *mods, ContentWriteRead **out, int *count, ContentRuleRead **rules, int *ruleCount) {
    SaveCursor c = {chunk->payload, chunk->payload + chunk->size, 0};
    *out = NULL, *count = 0, *rules = NULL, *ruleCount = 0;
    int version = saveCursorInt(&c);
    if (c.failed) return "bad_chunk";
    if (version != CONTENT_WRITES_VERSION && version != CONTENT_WRITES_RULES) return "other_version";
    unsigned low = (unsigned)saveCursorInt(&c), high = (unsigned)saveCursorInt(&c);
    int n = saveCursorInt(&c);
    if (c.failed || n < 0 || n > chunk->size / 16) return "bad_chunk";
    *mods = (u64)low | (u64)high << 32;
    ContentWriteRead *e = n ? malloc((size_t)n * sizeof *e) : NULL;
    if (n && !e) return "out_of_memory";
    for (int i = 0; i < n; i++) {
        e[i].kind = saveCursorInt(&c), e[i].index = saveCursorInt(&c), e[i].offset = saveCursorInt(&c), e[i].width = saveCursorInt(&c);
        if (c.failed || e[i].kind < 0 || e[i].kind >= CONTENT_KIND_COUNT || e[i].offset < 0 || e[i].width < 1 ||
            e[i].width > CONTENT_WRITE_WIDTH_MAX || c.end - c.at < e[i].width) {
            free(e);
            return "bad_chunk";
        }
        e[i].bytes = c.at;
        c.at += e[i].width;
    }
    const char *reason = version == CONTENT_WRITES_RULES ? readContentRules(&c, e, n, rules, ruleCount) : NULL;
    if (!reason && c.at != c.end) reason = "bad_chunk";
    if (reason) {
        free(e), free(*rules);
        *rules = NULL, *ruleCount = 0;
        return reason;
    }
    *out = e, *count = n;
    return NULL;
}

// ---- Where an entry may land ----------------------------------------------------------------------
static uintptr_t contentTableRva(int kind) {
    switch (kind) {
    case CONTENT_MONSTER: return RVA_MONSTER_TABLE;
    case CONTENT_WEAPON: return RVA_WEAPON_TABLE;
    case CONTENT_ITEM: return RVA_ITEM_TABLE;
    case CONTENT_CLASS: return RVA_CLASS_TABLE;
    case CONTENT_CLASS_RECRUITS: return RVA_CLASS_SIDE_A;
    case CONTENT_TERRAIN: return RVA_TERRAIN_TABLE;
    case CONTENT_RITUAL: return RVA_RITUAL_TABLE;
    default: return 0;
    }
}

static int contentBytesInRange(const unsigned char *bytes, int width, lua_Integer min, lua_Integer max) {
    lua_Integer s, u;
    if (width == 1) s = (signed char)bytes[0], u = bytes[0];
    else if (width == 2) {
        short v;
        memcpy(&v, bytes, 2);
        s = v, u = (unsigned short)v;
    } else if (width == 4) {
        int v;
        memcpy(&v, bytes, 4);
        s = v, u = (unsigned int)v;
    } else if (width == 8) {
        long long v;
        memcpy(&v, bytes, 8);
        s = u = v;
    } else return 0;
    return (s >= min && s <= max) || (u >= min && u <= max);
}

static int contentBytesZero(const unsigned char *bytes, int width) {
    for (int i = 0; i < width; i++)
        if (bytes[i]) return 0;
    return 1;
}

static long long contentBytesValue(const unsigned char *bytes, int width) {
    long long value = 0;
    memcpy(&value, bytes, (size_t)width);
    return width == 1 ? (signed char)value : width == 2 ? (short)value : width == 4 ? (int)value : value;
}

enum { CONTENT_PLACE_NONE, CONTENT_PLACE_BROKEN, CONTENT_PLACE_TAKES };

static int contentValuePlace(const ContentWriteRead *e, int row) {
    const GameVar *v = findGameVar(CONTENT_VALUES[row].name);
    int kind = CONTENT_VALUES[row].kind;
    if (!v || kind == CONTENT_CASTER_MAX_CAST || kind != e->kind) return CONTENT_PLACE_NONE;
    long long base = (long long)(v->addr - contentTableRva(kind)), at = (long long)e->offset - base;
    int count2 = v->count2 > 1 ? v->count2 : 1, stride2 = v->count2 > 1 ? v->stride2 : 0;
    lua_Integer min, max;
    if (v->type == T_TERRAIN_INCOME) {
        for (int r = 0; r < count2; r++)
            if (terrainIncomeField(r) >= 0 && e->offset == terrainIncomeField(r) && e->width == 2) return CONTENT_PLACE_TAKES;
        return CONTENT_PLACE_NONE;
    }
    if (v->type == T_RITUAL_SUMMONS)
        return e->offset == RITUAL_FX && e->width == RITUAL_FX_BYTES ? CONTENT_PLACE_TAKES : CONTENT_PLACE_NONE;
    if (v->type == T_CLASS_STDTROOPS || v->type == T_CLASS_ABILITY || v->type == T_MONSTER_ABILITY) return CONTENT_PLACE_NONE;
    if (at < 0 || (stride2 ? at % stride2 || at / stride2 >= count2 : at != 0)) return CONTENT_PLACE_NONE;
    if (v->type == T_STR) {
        int size = CONTENT_VALUES[row].nameSize;
        if (e->width == size) return e->bytes[size - 1] ? CONTENT_PLACE_BROKEN : CONTENT_PLACE_TAKES;
        return e->width == 1 && stride2 && at > 0 && gameVarShape(v).list == LIST_TO_EMPTY_NAME ? (e->bytes[0] ? CONTENT_PLACE_BROKEN : CONTENT_PLACE_TAKES)
                                                                                                : CONTENT_PLACE_NONE;
    }
    int width = v->type == T_MONSTER_ATTACK || v->type == T_I64 ? 8 : v->type == T_I16 ? 2 : 4;
    if (e->width != width) return CONTENT_PLACE_NONE;
    contentValueRange(v, &min, &max);
    if (contentBytesInRange(e->bytes, width, min, max)) {
        if (strcmp(v->name, "monsterSprite")) return CONTENT_PLACE_TAKES;
        int sprite;
        memcpy(&sprite, e->bytes, sizeof sprite);
        return isMonsterSprite(sprite) ? CONTENT_PLACE_TAKES : CONTENT_PLACE_BROKEN;
    }
    GameVarShape shape = gameVarShape(v);
    if (stride2 && at > 0 && !shape.nameBack && width == 4 &&
        ((shape.list == LIST_TO_BELOW_ZERO_I32 && contentBytesInRange(e->bytes, 4, -1, -1)) ||
         (shape.list == LIST_TO_BELOW_ONE_I32 && contentBytesZero(e->bytes, 4))))
        return CONTENT_PLACE_TAKES;
    return CONTENT_PLACE_BROKEN;
}

static const ContentWriteRead *contentReadEntries;
static int contentReadCount;

static long long contentFinalValue(int kind, int index, int offset, int width) {
    long long value = 0;
    for (int i = contentReadCount - 1; contentReadEntries && i >= 0; i--) {
        const ContentWriteRead *o = &contentReadEntries[i];
        if (o->kind != kind || o->index != index || o->offset != offset || o->width != width) continue;
        memcpy(&value, o->bytes, (size_t)width);
        return value;
    }
    const unsigned char *record = contentRecord(kind, index);
    if (record) memcpy(&value, record + offset, (size_t)width);
    return value;
}

static const char *weaponEntryRefusal(const ContentWriteRead *e) {
    const unsigned char *was = contentRecord(CONTENT_WEAPON, e->index);
    unsigned char now[WEAPON_SIZE];
    if (!was || (e->offset && e->offset != WEAPON_DMGTYPE && e->offset != WEAPON_DMG && e->offset != WEAPON_NEXT && e->offset != WEAPON_NEXT_DMG)) return NULL;
    memcpy(now, was, sizeof now);
    if (e->width > 0 && e->offset + e->width <= WEAPON_SIZE) memcpy(now + e->offset, e->bytes, (size_t)e->width);
    int count = lastWeaponNumber() + 1, *nexts = contentReadEntries && e->offset == WEAPON_NEXT ? malloc((size_t)count * sizeof *nexts) : NULL;
    for (int w = 0; nexts && w < count; w++) nexts[w] = weaponInt(contentRecord(CONTENT_WEAPON, w), WEAPON_NEXT);
    for (int i = 0; contentReadEntries && i < contentReadCount; i++) {
        const ContentWriteRead *o = &contentReadEntries[i];
        if (o->kind != CONTENT_WEAPON || o->offset < 0 || o->width < 1 || o->width > WEAPON_SIZE - o->offset) continue;
        if (o->index == e->index) memcpy(now + o->offset, o->bytes, (size_t)o->width);
        if (nexts && o->offset == WEAPON_NEXT && o->width == 4 && o->index >= 0 && o->index < count) memcpy(&nexts[o->index], o->bytes, 4);
    }
    const char *reason = weaponWriteRefusal(e->index, was, now, nexts);
    free(nexts);
    return reason;
}

static int isAttackEntryHuge(const ContentWriteRead *e) {
    long long at = (long long)e->offset - MONSTER_ATTACKS;
    if (at < 0 || at >= MONSTER_ATTACK_MAX * MONSTER_ATTACK_SIZE || e->width != 8) return 0;
    int row = e->offset - (int)(at % MONSTER_ATTACK_SIZE), field = (int)(at % MONSTER_ATTACK_SIZE);
    long long own = contentBytesValue(e->bytes, 8), type = field ? contentFinalValue(CONTENT_MONSTER, e->index, row, 8) : own;
    return type >= 1 && !isAttackValue(type, field == MONSTER_ATTACK_WEAPON ? own : contentFinalValue(CONTENT_MONSTER, e->index, row + MONSTER_ATTACK_WEAPON, 8),
                                       field == MONSTER_ATTACK_VALUE ? own : contentFinalValue(CONTENT_MONSTER, e->index, row + MONSTER_ATTACK_VALUE, 8));
}

static int isRuleNumberEntry(const ContentWriteRead *e) {
    const unsigned char *record = e->kind == CONTENT_RITUAL && e->offset >= RITUAL_FX && e->offset < RITUAL_FX + RITUAL_FX_BYTES ? contentRecord(CONTENT_RITUAL, e->index) : NULL;
    if (!record || e->width > RITUAL_FX + RITUAL_FX_BYTES - e->offset) return 0;
    unsigned char left[RITUAL_FX_BYTES], own[RITUAL_FX_BYTES];
    memcpy(left, record + RITUAL_FX, sizeof left), memcpy(own, left, sizeof own);
    memcpy(own + (e->offset - RITUAL_FX), e->bytes, (size_t)e->width);
    for (int i = 0; contentReadEntries && i < contentReadCount; i++) {
        const ContentWriteRead *o = &contentReadEntries[i];
        if (o->kind == CONTENT_RITUAL && o->index == e->index && o->offset >= RITUAL_FX && o->offset < RITUAL_FX + RITUAL_FX_BYTES &&
            o->width <= RITUAL_FX + RITUAL_FX_BYTES - o->offset)
            memcpy(left + (o->offset - RITUAL_FX), o->bytes, (size_t)o->width);
    }
    if (!contentReadEntries) memcpy(left, own, sizeof left);
    for (int s = 0; s < RITUAL_FX_MAX; s++) {
        int at = RITUAL_FX + s * RITUAL_FX_SIZE, isId = e->offset <= at && e->offset + e->width > at;
        int isValue = e->offset <= at + RITUAL_FX_VALUE && e->offset + e->width > at + RITUAL_FX_VALUE;
        long long value, leftValue, was;
        int id = listedEffect(own, s, &value), leftId = listedEffect(left, s, &leftValue), wasId = listedEffect(record + RITUAL_FX, s, &was);
        if (isValue && isTerrainRuleNumber(value) && (isNearbyEffect(leftId) || isNearbyEffect(id))) return 1;
        if (isId && !isValue && isNearbyEffect(id) && !isNearbyEffect(wasId) && (isTerrainRuleNumber(leftValue) || isTerrainRuleNumber(was))) return 1;
    }
    return 0;
}

static const char *contentWriteEntryRefusal(const ContentWriteRead *e) {
    const unsigned char *terrain = e->kind == CONTENT_TERRAIN && e->offset == TERRAIN_FLAGS && e->width == 8 ? contentRecord(CONTENT_TERRAIN, e->index) : NULL;
    if (terrain) {
        unsigned long long old, bits;
        memcpy(&old, terrain + TERRAIN_FLAGS, sizeof old);
        memcpy(&bits, e->bytes, sizeof bits);
        if (!isTerrainFlagsWrite(e->index, old, bits)) return "out_of_range";
    }
    if (e->kind == CONTENT_WEAPON && (e->offset == WEAPON_FLYMODE || e->offset == WEAPON_FLYLOOK) && e->width == 4) {
        int own;
        memcpy(&own, e->bytes, sizeof own);
        int mode = e->offset == WEAPON_FLYMODE ? own : (int)contentFinalValue(CONTENT_WEAPON, e->index, WEAPON_FLYMODE, 4);
        int look = e->offset == WEAPON_FLYLOOK ? own : (int)contentFinalValue(CONTENT_WEAPON, e->index, WEAPON_FLYLOOK, 4);
        if (!isFlyPair(mode, look)) return "out_of_range";
    }
    const char *weapon = e->kind == CONTENT_WEAPON ? weaponEntryRefusal(e) : NULL;
    if (weapon) return weapon;
    if (e->kind == CONTENT_MONSTER && isAttackEntryHuge(e)) return "out_of_range";
    if (isRuleNumberEntry(e)) return "out_of_range";
    if (e->kind == CONTENT_RITUAL && ((e->offset == RITUAL_LEVEL && e->width == 4) || (e->offset == RITUAL_FLAGS && e->width == 8))) {
        long long own = contentBytesValue(e->bytes, e->width);
        int level = (int)(e->offset == RITUAL_LEVEL ? own : contentFinalValue(CONTENT_RITUAL, e->index, RITUAL_LEVEL, 4));
        const unsigned char *ritual = contentRecord(CONTENT_RITUAL, e->index);
        if (ritual && !isRitualLevelWrite(ritual, level, (unsigned long long)(e->offset == RITUAL_FLAGS ? own : contentFinalValue(CONTENT_RITUAL, e->index, RITUAL_FLAGS, 8))))
            return "out_of_range";
    }
    if (e->kind == CONTENT_CASTER_MAX_CAST)
        return e->offset || e->width != 2 ? "no_place" : contentBytesInRange(e->bytes, 2, 0, COMMANDER_CAST_MAX) ? NULL : "out_of_range";
    if (e->kind == CONTENT_NOEXPLODE) return e->offset || e->width != 1 ? "no_place" : e->bytes[0] > 1 ? "out_of_range" : NULL;
    if (e->kind == CONTENT_MOVE_WORD)
        return e->offset < 0 || e->offset >= MOVE_WORD_PLACE(MOVE_WORD_COUNT, 0) || e->width != 1 ? "no_place" : e->bytes[0] > 1 ? "out_of_range" : NULL;
    if (e->kind == CONTENT_MIN_RANGE) return e->offset || e->width != 4 ? "no_place" : NULL;
    if (e->kind == CONTENT_CHAIN) {
        if (e->offset < 0 || e->offset % 4 || e->offset / 4 >= CHAIN_FIELD_COUNT || e->width != 4) return "no_place";
        int value;
        memcpy(&value, e->bytes, sizeof value);
        return chainFieldInRange(e->offset / 4, value) ? NULL : "out_of_range";
    }
    if (e->kind == CONTENT_WEAPON_TRAITS) return NULL;
    int broken = 0;
    for (size_t i = 0; e->kind <= CONTENT_RITUAL && i < sizeof RECORD_WORDS / sizeof RECORD_WORDS[0]; i++) {
        const RecordWord *row = &RECORD_WORDS[i];
        if (row->record != e->kind || row->offset != e->offset || row->kind == WORD_ABILITY) continue;
        if (row->kind == WORD_FLAG || row->kind == WORD_FLAG_CLEAR) {
            if (e->width == (row->size == 4 ? 4 : 8)) return NULL;
            continue;
        }
        if (e->width != row->size) continue;
        lua_Integer min, max;
        recordWordRange(e->kind, row, &min, &max);
        const unsigned char *record = contentRecord(e->kind, e->index);
        int level = e->kind == CONTENT_RITUAL && row->offset == RITUAL_LEVEL;
        if (record && !level && !isRecordFieldNumber(e->kind, record, row, contentBytesValue(e->bytes, e->width), &(lua_Integer){0}, &(lua_Integer){0})) return "out_of_range";
        if (contentBytesInRange(e->bytes, e->width, min, max)) return NULL;
        if (e->kind == CONTENT_WEAPON && row->offset == WEAPON_LOOK) {
            int look;
            memcpy(&look, e->bytes, sizeof look);
            if (customLookOf(look)) return NULL;
        }
        broken = 1;
    }
    if (e->kind == CONTENT_MONSTER || e->kind == CONTENT_ITEM || e->kind == CONTENT_CLASS || e->kind == CONTENT_TERRAIN || e->kind == CONTENT_RITUAL) {
        AbilityPairs a = abilityPairsOf(e->kind);
        long long at = (long long)e->offset - a.offset;
        if (at >= 0 && at < (long long)a.count * a.stride && at % a.stride == 0) {
            long long id = 0;
            if (e->width == a.stride) memcpy(&id, e->bytes, (size_t)a.idWidth);
            if (e->width == a.stride && (a.idWidth == 8 ? id : (int)id) >= 1) {
                if (!isRecordAbilityValue(e->kind, e->index, a.idWidth == 8 ? id : (int)id, contentBytesValue(e->bytes + a.valueAt, a.valueWidth), &(lua_Integer){0},
                                          &(lua_Integer){0}))
                    return "out_of_range";
                if (a.valueWidth == 8 || contentBytesInRange(e->bytes + a.valueAt, 4, INT_MIN, INT_MAX)) return NULL;
            } else if (e->width == a.idWidth && contentBytesZero(e->bytes, e->width)) return NULL;
            broken = 1;
        }
    }
    if (e->kind == CONTENT_WEAPON && e->offset == WEAPON_SOUND_PAIRS && e->width == (int)(2 * WEAPON_SOUND_PAIRS_MAX * sizeof(int))) {
        int pairs[2 * WEAPON_SOUND_PAIRS_MAX];
        memcpy(pairs, e->bytes, sizeof pairs);
        for (int i = 0; i < WEAPON_SOUND_PAIRS_MAX && pairs[2 * i]; i++)
            if (pairs[2 * i] == weaponSoundPairKind("reloadsnd") && !isSoundNumber(pairs[2 * i + 1])) return "out_of_range";
        return NULL;
    }
    for (int row = 0; row < (int)(sizeof CONTENT_VALUES / sizeof CONTENT_VALUES[0]); row++) {
        int fares = contentValuePlace(e, row);
        if (fares == CONTENT_PLACE_TAKES) return NULL;
        broken = broken || fares == CONTENT_PLACE_BROKEN;
    }
    return broken ? "out_of_range" : "no_place";
}

#define CONTENT_WRITES_DROPS_LOGGED 8

static void useContentWritesChunk(const SaveChunk *chunk, SaveFile kind) {
    if (kind != SAVE_FILE_SAVE || netRoleNow() == NET_ROLE_OFFICIAL) return;
    int undone = undoPlayContentWrites(), applied = 0, dropped = 0, n = 0, ruleCount = 0;
    const char *reason = NULL;
    ContentWriteRead *e = NULL;
    ContentRuleRead *rules = NULL;
    u64 mods = 0;
    if (chunk) reason = readContentWritesPayload(chunk, &mods, &e, &n, &rules, &ruleCount);
    if (chunk && !reason && n && mods != contentModsFingerprint()) {
        writeLogWarning("content_writes_dropped", "file=save reason=mods_differ entries=%d", n);
        dropped = n, n = 0;
    }
    if (reason) writeLogWarning("content_writes_dropped", "file=save reason=%s", reason);
    contentReadEntries = e, contentReadCount = n;
    contentWriteUnlisted = 0;
    for (int i = 0; i < n; i++) {
        unsigned char list[RITUAL_FX_BYTES];
        int isList = ruleCount && isEffectListWrite(e[i].kind, e[i].offset, e[i].width);
        const char *why = contentWriteEntryRefusal(&e[i]);
        if (!why && isList && !putListedRules(&e[i], i, rules, ruleCount, list)) why = "out_of_memory";
        if (!why) why = writeContent(e[i].kind, e[i].index, e[i].offset, isList ? list : e[i].bytes, e[i].width);
        if (why) {
            if (dropped < CONTENT_WRITES_DROPS_LOGGED)
                writeLogWarning("content_writes_dropped", "file=save reason=%s at=%d kind=%d index=%d offset=%d width=%d", why, i, e[i].kind, e[i].index,
                                e[i].offset, e[i].width);
            dropped++;
        } else applied++;
    }
    contentReadEntries = NULL, contentReadCount = 0;
    free(e), free(rules);
    if (chunk || undone) writeLog("content_writes_read", "undone=%d applied=%d dropped=%d role=%d", undone, applied, dropped, netRoleNow());
}
