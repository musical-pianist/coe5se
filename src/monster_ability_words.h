#pragma once

#define ABILITY_WORD_ALONE  1

static int abilityWordValue(const char *args, int alone) {
    if (alone) return !isFlagOff(args);
    return (int)(unsigned)gameFirstNumber(args);
}

static void abilityWordLine(const char *word, int ability, int alone, const char *args, int mod, int level) {
    if (level != 2) return;
    int value = abilityWordValue(args, alone);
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
        if (alone) {
            refuseC5mLine(word, spellModName(mod), "no_monster", "line=%d item=%.48s", G32(RVA_MOD_LINE), (const char *)itemRecord);
            return;
        }
        records++;
        if (!setAbilityPair((int *)(itemRecord + ITEM_ABILITIES), ITEM_ABILITY_PAIRS, ability, value, 0))
            refuseC5mLine(word, spellModName(mod), "too_many_abilities", "line=%d item=%.48s max=%d", G32(RVA_MOD_LINE),
                          (const char *)itemRecord, ITEM_ABILITY_PAIRS);
    }
    if (!records)
        refuseC5mLine(word, spellModName(mod), alone ? "no_monster" : "no_monster_or_item", "line=%d", G32(RVA_MOD_LINE));
}

static void rangeBonusLine(const char *args, int mod, int level) {
    abilityWordLine("rangebonus", MONSTER_ABILITY_RANGE_BONUS, 0, args, mod, level);
}

static void mirrorCloakingLine(const char *args, int mod, int level) {
    abilityWordLine("mirrorcloaking", MONSTER_ABILITY_MIRROR_CLOAKING, 0, args, mod, level);
}

static void magicTattooLine(const char *args, int mod, int level) {
    abilityWordLine("magictattoo", MONSTER_ABILITY_MAGIC_TATTOO, ABILITY_WORD_ALONE, args, mod, level);
}

static void bringerOfPlentyLine(const char *args, int mod, int level) {
    abilityWordLine("bringerofplenty", MONSTER_ABILITY_BRINGER_OF_PLENTY, 0, args, mod, level);
}

static void limitGemLine(const char *args, int mod, int level) {
    abilityWordLine("limitgem", MONSTER_ABILITY_LIMITED_GEM_BONUS, 0, args, mod, level);
}

static void abilityWordsInit(void) {
    int words = apiAddModCommand("rangebonus", rangeBonusLine) + apiAddModCommand("mirrorcloaking", mirrorCloakingLine) +
                apiAddModCommand("magictattoo", magicTattooLine) + apiAddModCommand("bringerofplenty", bringerOfPlentyLine) +
                apiAddModCommand("limitgem", limitGemLine);
    writeResultLog(words == 5, "ability_words_installed", "words=%d of 5", words);
}
