#include "modules/dungeon_floor_switch_owners.h"

/* Jump table of the switch in choose_random_region_feature. */
const void *const D_80016000[13] __attribute__((aligned(4))) = {
    ((u8 *)choose_random_region_feature + 0x50),
    ((u8 *)choose_random_region_feature + 0x5C),
    ((u8 *)choose_random_region_feature + 0x94),
    ((u8 *)choose_random_region_feature + 0x114),
    ((u8 *)choose_random_region_feature + 0xCC),
    ((u8 *)choose_random_region_feature + 0x104),
    ((u8 *)choose_random_region_feature + 0x104),
    ((u8 *)choose_random_region_feature + 0x104),
    ((u8 *)choose_random_region_feature + 0x104),
    ((u8 *)choose_random_region_feature + 0x104),
    ((u8 *)choose_random_region_feature + 0x104),
    ((u8 *)choose_random_region_feature + 0x104),
    ((u8 *)choose_random_region_feature + 0x104)
};
