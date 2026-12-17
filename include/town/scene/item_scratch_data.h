#ifndef TOWN_SCENE_ITEM_SCRATCH_DATA_H
#define TOWN_SCENE_ITEM_SCRATCH_DATA_H

#include "common.h"
#include "shared/dungeon_item_entries.h"

typedef struct {
    u8 pad_00[0x20];
    DungeonItemEntry pending_item;
    u8 pad_24[0x3C];
} TownSystemScratch;

extern TownSystemScratch town_system_scratch;

#endif
