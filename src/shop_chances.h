#pragma once

#define SHOP_ROLL_SIDES 100
#define SHOP_TEMPLES_MAX 5
#define SHOP_LIBRARIES_MAX 10

// @platform-split shop_last_roll_came: an int on Windows, a byte on Mac
#ifndef __APPLE__
typedef int ShopRollCame;
#else
typedef unsigned char ShopRollCame;
#endif

static void setNextRandom(int n) {
    unsigned value = ((const unsigned *)GAME_PTR(RVA_RANDOM_TABLE))[G32(RVA_RANDOM_INDEX)];
    int shift = G32(RVA_RANDOM_SHIFT);
    G32(RVA_RANDOM_XOR) = (int)((value << (30 - shift) | value >> shift) ^ (unsigned)n);
}

typedef struct {
    unsigned char block[PLAYER_BLOCK_SIZE], message[MESSAGE_SIZE];
    int player, slot, lastMessage, index, shift, xorWith, katabaticFirst, rulershipSlot;
    ShopRollCame came;
} ShopRollKept;
static void keepShopRoll(ShopRollKept *k, int player) {
    k->player = player, k->slot = 0, k->lastMessage = G32(RVA_MESSAGE_LAST);
    while (k->slot <= k->lastMessage && *(const short *)(shopMessage(k->slot) + MESSAGE_TO) >= 0) k->slot++;
    k->index = G32(RVA_RANDOM_INDEX), k->shift = G32(RVA_RANDOM_SHIFT), k->xorWith = G32(RVA_RANDOM_XOR);
    k->katabaticFirst = G32(RVA_GEN_KATABATIC_FIRST), k->rulershipSlot = G32(RVA_RULERSHIP_SLOT);
    k->came = *(ShopRollCame *)GAME_PTR(RVA_SHOP_LAST_ROLL_CAME);
    memcpy(k->block, playerSlotAddress(RVA_SLOT_NAME, player, PLAYER_BLOCK_SIZE), sizeof k->block);
    memcpy(k->message, shopMessage(k->slot), sizeof k->message);
}
static void putBackShopRoll(const ShopRollKept *k) {
    memcpy(playerSlotAddress(RVA_SLOT_NAME, k->player, PLAYER_BLOCK_SIZE), k->block, sizeof k->block);
    memcpy(shopMessage(k->slot), k->message, sizeof k->message);
    G32(RVA_MESSAGE_LAST) = k->lastMessage;
    G32(RVA_RANDOM_INDEX) = k->index, G32(RVA_RANDOM_SHIFT) = k->shift, G32(RVA_RANDOM_XOR) = k->xorWith;
    G32(RVA_GEN_KATABATIC_FIRST) = k->katabaticFirst, G32(RVA_RULERSHIP_SLOT) = k->rulershipSlot;
    *(ShopRollCame *)GAME_PTR(RVA_SHOP_LAST_ROLL_CAME) = k->came;
}

typedef struct { int temples, libraries; } ShopRollCounts;
static ShopRollCounts countForShopRoll(int player) {
    ShopRollCounts c = {recBonusCountOf(player, REC_BONUS_TEMPLES, NULL), recBonusCountOf(player, REC_BONUS_LIBRARIES, NULL)};
    if (c.temples > SHOP_TEMPLES_MAX) c.temples = SHOP_TEMPLES_MAX;
    if (c.libraries > SHOP_LIBRARIES_MAX) c.libraries = SHOP_LIBRARIES_MAX;
    return c;
}

static int shopRollGives(const ShopRollKept *kept, const unsigned char *rolled, ShopRollCounts counts, int n) {
    int player = kept->player;
    PSLOT32(RVA_SHOP_LAST, player, PLAYER_BLOCK_SIZE) = -1;
    *(ShopRollCame *)GAME_PTR(RVA_SHOP_LAST_ROLL_CAME) = 1;
    setNextRandom(n);
    storedTexts.off++;
    GAME_FN(ShopProcessOfferFn, RVA_SHOP_PROCESS_OFFER)(player, (void *)(uintptr_t)rolled, counts.temples, counts.libraries, 0);
    storedTexts.off--;
    int came = PSLOT32(RVA_SHOP_LAST, player, PLAYER_BLOCK_SIZE) >= 0;
    putBackShopRoll(kept);
    return came;
}

static int shopRollChance(int player, const unsigned char *record, ShopRollCounts counts) {
    static ShopRollKept kept;
    int own = *(const int *)(record + RECRUIT_CHANCE);
    if (own < SHOP_ROLL_SIDES && !shopHasCitadelIn(player, *(const int *)(record + RECRUIT_TERRAIN))) return 0;
    keepShopRoll(&kept, player);
    unsigned char copy[CLASS_RECRUIT_SIZE];
    const unsigned char *rolled = recBonusOfferCopy(player, record, copy) ? copy : record;
    struct RecBonusRoll outer = recBonusRoll;
    recBonusRoll.record = record, recBonusRoll.rolled = rolled;
    int chance = 0;
    if (shopRollGives(&kept, rolled, counts, 0)) {
        if (own == -1) chance = -1;
        else if (shopRollGives(&kept, rolled, counts, SHOP_ROLL_SIDES - 1)) chance = SHOP_ROLL_SIDES;
        else {
            int low = 1, high = SHOP_ROLL_SIDES - 1;
            while (low < high) {
                int n = (low + high) / 2;
                if (shopRollGives(&kept, rolled, counts, n)) low = n + 1;
                else high = n;
            }
            chance = low;
        }
    }
    recBonusRoll = outer;
    return chance;
}

static void classRecruitChances(int player, int cls, int *chances) {
    const unsigned char *list = tableAddress(TABLE_CLASS_RECRUITS) + (size_t)cls * CLASS_RECRUITS_SIZE;
    ShopRollCounts counts = countForShopRoll(player);
    for (int i = 0; i < CLASS_RECRUITS_MAX; i++) {
        const unsigned char *record = list + (size_t)i * CLASS_RECRUIT_SIZE;
        if (!record[RECRUIT_MONSTER_NAME]) break;
        chances[i] = monsterByName((const char *)record + RECRUIT_MONSTER_NAME) < 0 ? 0 : shopRollChance(player, record, counts);
    }
}
