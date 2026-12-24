#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef struct {
    const char *name;
    uintptr_t code, data;
    unsigned char dispAt, size;
} DataAnchor;
static const DataAnchor DATA_ANCHORS[] = {
    {"class_table", RVA_FIND_CLASS_TABLE_REF, RVA_CLASS_TABLE, 3, 7},
    {"item_table", RVA_FIND_ITEM_TABLE_REF, RVA_ITEM_TABLE, 3, 7},
    {"monster_table", RVA_FIND_MONSTER_TABLE_REF, RVA_MONSTER_TABLE, 3, 7},
    {"weapon_table", RVA_FIND_WEAPON_TABLE_REF, RVA_WEAPON_TABLE, 3, 7},
    {"turn", RVA_FORCE_PRIMAL_START, RVA_TURN, 2, 7},
    {"mod_count", RVA_MOD_ERROR_LAST_MOD_READ, RVA_MOD_LAST_INDEX, 2, 6},
    {"user_folder", RVA_OLD_WORKSHOP_READ, RVA_USER_DIR, 3, 7},
    {"map_width", RVA_RESET_SQUARE_CACHE, RVA_MAP_W, 2, 6},
    {"slot_controller", RVA_REPLACE_CONTROLLER, RVA_SLOT_CONTROLLER, 3, 7},
    {"unit_count", RVA_FIGHT_LOOT_LOOP, RVA_UNIT_COUNT, 2, 6},
    {"last_commander", RVA_DROWN_COMMANDER_SEARCH, RVA_LAST_COMMANDER, 2, 7},
};
#define DATA_ANCHOR_COUNT (int)(sizeof DATA_ANCHORS / sizeof DATA_ANCHORS[0])

static uintptr_t anchorTarget(const DataAnchor *a, const unsigned char *at) {
#ifdef __APPLE__
    uint32_t page, use;
    memcpy(&page, at, 4), memcpy(&use, at + 4, 4);
    if ((page & 0x9f000000u) != 0x90000000u || ((use >> 5) & 31) != (page & 31)) return 0;
    int64_t pages = (int32_t)((((page >> 5) & 0x7ffff) << 2 | ((page >> 29) & 3)) << 11) >> 11;
    uint32_t offset = (use >> 10) & 0xfff;
    if ((use & 0xff800000u) == 0x91000000u) offset <<= (use >> 22) & 1 ? 12 : 0;
    else if ((use & 0x3b000000u) == 0x39000000u) offset <<= use >> 30;
    else return 0;
    return (uintptr_t)((int64_t)(a->code & ~(uintptr_t)0xfff) + pages * 4096 + offset);
#else
    int32_t displacement;
    if ((at[a->dispAt - 1] & 0xc7) != 0x05) return 0;
    memcpy(&displacement, at + a->dispAt, 4);
    return (uintptr_t)((int64_t)a->code + a->size + displacement);
#endif
}

static int countDataAnchors(const unsigned char *code, size_t size, uintptr_t codeAt, const char **moved) {
    int held = 0;
    *moved = NULL;
    for (int i = 0; i < DATA_ANCHOR_COUNT; i++) {
        const DataAnchor *a = &DATA_ANCHORS[i];
        if (size >= 8 && a->code >= codeAt && a->code - codeAt <= size - 8 && anchorTarget(a, code + (a->code - codeAt)) == a->data) held++;
        else if (!*moved) *moved = a->name;
    }
    return held;
}
