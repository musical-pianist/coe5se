#pragma once

#define ABILITY_WORD_ALONE         1
#define ABILITY_WORD_MONSTER_ONLY  2

static int abilityWordValue(const char *args, int alone) {
    if (alone) return !isFlagOff(args);
    return (int)(unsigned)gameFirstNumber(args);
}

static void abilityWordLine(const char *word, int ability, int kinds, const char *args, int mod, int level) {
    if (level != 2) return;
    int value = abilityWordValue(args, kinds & ABILITY_WORD_ALONE);
    int monster = G32(RVA_MONSTER_CURRENT), item = G32(RVA_ITEM_CURRENT), records = 0;
    unsigned char *record = monsterRecord(monster);
    if (record) {
        records++;
        if (!setAbilityPair((int *)(record + MONSTER_ABILITIES), MONSTER_ABILITY_PAIRS, ability, value, 1))
            refuseC5mLine(word, spellModName(mod), "too_many_abilities", "line=%d monster=%.48s max=%d", G32(RVA_MOD_LINE),
                          (const char *)record, MONSTER_ABILITY_PAIRS);
    }
    if (item >= 0 && item < tableRecords(TABLE_ITEM)) {
        unsigned char *itemRecord = tableAddress(TABLE_ITEM) + (size_t)item * ITEM_SIZE;
        if (kinds & ABILITY_WORD_MONSTER_ONLY) {
            refuseC5mLine(word, spellModName(mod), "no_monster", "line=%d item=%.48s", G32(RVA_MOD_LINE), (const char *)itemRecord);
            return;
        }
        records++;
        if (!setAbilityPair((int *)(itemRecord + ITEM_ABILITIES), ITEM_ABILITY_PAIRS, ability, value, 0))
            refuseC5mLine(word, spellModName(mod), "too_many_abilities", "line=%d item=%.48s max=%d", G32(RVA_MOD_LINE),
                          (const char *)itemRecord, ITEM_ABILITY_PAIRS);
    }
    if (!records)
        refuseC5mLine(word, spellModName(mod), kinds & ABILITY_WORD_MONSTER_ONLY ? "no_monster" : "no_monster_or_item", "line=%d", G32(RVA_MOD_LINE));
}

static void rangeBonusLine(const char *args, int mod, int level) {
    abilityWordLine("rangebonus", MONSTER_ABILITY_RANGE_BONUS, 0, args, mod, level);
}

static void mirrorCloakingLine(const char *args, int mod, int level) {
    abilityWordLine("mirrorcloaking", MONSTER_ABILITY_MIRROR_CLOAKING, 0, args, mod, level);
}

static void magicTattooLine(const char *args, int mod, int level) {
    abilityWordLine("magictattoo", MONSTER_ABILITY_MAGIC_TATTOO, ABILITY_WORD_ALONE | ABILITY_WORD_MONSTER_ONLY, args, mod, level);
}

static void bringerOfPlentyLine(const char *args, int mod, int level) {
    abilityWordLine("bringerofplenty", MONSTER_ABILITY_BRINGER_OF_PLENTY, 0, args, mod, level);
}

static void limitGemLine(const char *args, int mod, int level) {
    abilityWordLine("limitgem", MONSTER_ABILITY_LIMITED_GEM_BONUS, 0, args, mod, level);
}

static void wallCoverLine(const char *args, int mod, int level) {
    abilityWordLine("wallcover", MONSTER_ABILITY_WALL_COVER, 0, args, mod, level);
    noteWallWordLine("wallcover", MONSTER_ABILITY_WALL_COVER, mod, level);
}

static void wallRangeBonusLine(const char *args, int mod, int level) {
    abilityWordLine("wallrangebonus", MONSTER_ABILITY_WALL_RANGE_BONUS, 0, args, mod, level);
    noteWallWordLine("wallrangebonus", MONSTER_ABILITY_WALL_RANGE_BONUS, mod, level);
}

// ---- The three-part entity ------------------------------------------------------------------------
typedef struct {
    int monster, line;
    char mod[64];
} TripleEntity;

static TripleEntity *tripleEntities;
static int tripleEntityCount, tripleEntityCapacity;

static TripleEntity *tripleEntityOf(int monster) {
    if (!monsterRecord(monster)) return NULL;
    for (int i = 0; i < tripleEntityCount; i++)
        if (tripleEntities[i].monster == monster) return &tripleEntities[i];
    if (!growList((void **)&tripleEntities, &tripleEntityCapacity, tripleEntityCount + 1, sizeof *tripleEntities)) return NULL;
    tripleEntities[tripleEntityCount] = (TripleEntity){.monster = monster};
    return &tripleEntities[tripleEntityCount++];
}

static void tripleEntityLine(const char *args, int mod, int level) {
    abilityWordLine("tripleentity", MONSTER_ABILITY_TRIPLE_ENTITY, ABILITY_WORD_MONSTER_ONLY, args, mod, level);
    TripleEntity *entity = level == 2 ? tripleEntityOf(G32(RVA_MONSTER_CURRENT)) : NULL;
    if (!entity) return;
    entity->line = G32(RVA_MOD_LINE);
    snprintf(entity->mod, sizeof entity->mod, "%s", spellModName(mod));
    if (monsterAbility(entity->monster, MONSTER_ABILITY_TRIPLE_ENTITY) <= 0) return;
    if (entity->monster >= FIRST_MOD_MONSTER_SLOT && monsterAbility(entity->monster, MONSTER_ABILITY_UNIFICATION) > 0)
        setAbilityPair((int *)(monsterRecord(entity->monster) + MONSTER_ABILITIES), MONSTER_ABILITY_PAIRS, MONSTER_ABILITY_UNIFICATION, 0, 1);
}

static void tripleEntitySpellPathLine(const char *args, int mod, int level) {
    abilityWordLine("tripleentityspellpath", MONSTER_ABILITY_TRIPLE_ENTITY_PATH, ABILITY_WORD_MONSTER_ONLY, args, mod, level);
}

static void tripleEntityTerrainLine(const char *args, int mod, int level) {
    abilityWordLine("tripleentityterrain", MONSTER_ABILITY_TRIPLE_ENTITY_TERRAIN, ABILITY_WORD_MONSTER_ONLY, args, mod, level);
}

static void clearMonsterTripleEntity(int monster) {
    for (int i = 0; i < tripleEntityCount; i++)
        if (tripleEntities[i].monster == monster) tripleEntities[i] = (TripleEntity){.monster = monster};
}

static int copyMonsterTripleEntity(int source, int target) {
    clearMonsterTripleEntity(target);
    for (int i = 0; i < tripleEntityCount; i++) {
        if (tripleEntities[i].monster != source) continue;
        TripleEntity copy = tripleEntities[i];
        TripleEntity *to = tripleEntityOf(target);
        if (!to) return 0;
        copy.monster = target;
        *to = copy;
        break;
    }
    return 1;
}

static void tripleEntitiesBeforePass(int level) {
    if (level == 2) tripleEntityCount = 0;
}

static PRINTF_FORMAT(5, 6) void warnC5mLine(const char *event, const char *word, const char *mod, const char *reason, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    logRefusal(event, word, "mod", mod, reason, fmt, ap);
    va_end(ap);
}

static int isTripleEntityInRow(int monster, int part) {
    if (part < 1 || part > 3) return 0;
    for (int k = 1; k <= 3; k++)
        if (monsterAbility(monster - part + k, MONSTER_ABILITY_TRIPLE_ENTITY) != k) return 0;
    return 1;
}

static int isTripleEntityUnique(int monster, int part) {
    for (int k = 1; k <= 3; k++)
        if (monsterAbility(monster - part + k, MONSTER_ABILITY_UNIQUE) <= 0) return 0;
    return 1;
}

static void checkTripleEntityGathering(const TripleEntity *entity, int part) {
    int terrain = monsterAbility(entity->monster, MONSTER_ABILITY_TRIPLE_ENTITY_TERRAIN);
    if (!terrain || isTripleEntityUnique(entity->monster, part)) return;
    warnC5mLine("tripleentity_gathers_many", "tripleentity", entity->mod, "not_unique", "line=%d monster=%.48s part=%d terrain=%d",
                entity->line, (const char *)monsterRecord(entity->monster), part, terrain);
}

static void tripleEntitiesAfterPass(int level) {
    if (level != 2) return;
    for (int i = 0; i < tripleEntityCount; i++) {
        const TripleEntity *entity = &tripleEntities[i];
        int part = monsterAbility(entity->monster, MONSTER_ABILITY_TRIPLE_ENTITY);
        if (!entity->line || part <= 0) continue;
        checkTripleEntityGathering(entity, part);
        if (isTripleEntityInRow(entity->monster, part)) continue;
        warnC5mLine("tripleentity_parts_apart", "tripleentity", entity->mod, "not_three_in_a_row", "line=%d monster=%.48s part=%d",
                    entity->line, (const char *)monsterRecord(entity->monster), part);
    }
}

static void abilityWordsInit(void) {
    int words = apiAddModCommand("rangebonus", rangeBonusLine) + apiAddModCommand("mirrorcloaking", mirrorCloakingLine) +
                apiAddModCommand("magictattoo", magicTattooLine) + apiAddModCommand("bringerofplenty", bringerOfPlentyLine) +
                apiAddModCommand("limitgem", limitGemLine) + apiAddModCommand("wallcover", wallCoverLine) +
                apiAddModCommand("wallrangebonus", wallRangeBonusLine) + apiAddModCommand("tripleentity", tripleEntityLine) +
                apiAddModCommand("tripleentityspellpath", tripleEntitySpellPathLine) + apiAddModCommand("tripleentityterrain", tripleEntityTerrainLine);
    writeResultLog(words == 10, "ability_words_installed", "words=%d of 10", words);
}
