#include "modules/dungeon_floor_switch_owners.h"

/* Jump table of the switch in init_random_floor_item_parameters. */
const void *const D_80016034[18] __attribute__((aligned(4))) = {
    ((u8 *)init_random_floor_item_parameters + 0x120),
    ((u8 *)init_random_floor_item_parameters + 0x120),
    ((u8 *)init_random_floor_item_parameters + 0x120),
    ((u8 *)init_random_floor_item_parameters + 0x58),
    ((u8 *)init_random_floor_item_parameters + 0x120),
    ((u8 *)init_random_floor_item_parameters + 0x120),
    ((u8 *)init_random_floor_item_parameters + 0x120),
    ((u8 *)init_random_floor_item_parameters + 0x120),
    ((u8 *)init_random_floor_item_parameters + 0x120),
    ((u8 *)init_random_floor_item_parameters + 0x120),
    ((u8 *)init_random_floor_item_parameters + 0x120),
    ((u8 *)init_random_floor_item_parameters + 0x120),
    ((u8 *)init_random_floor_item_parameters + 0x120),
    ((u8 *)init_random_floor_item_parameters + 0x120),
    ((u8 *)init_random_floor_item_parameters + 0x80),
    ((u8 *)init_random_floor_item_parameters + 0xC4),
    ((u8 *)init_random_floor_item_parameters + 0x94),
    ((u8 *)init_random_floor_item_parameters + 0xEC)
};
