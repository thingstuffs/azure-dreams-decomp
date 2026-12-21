#ifndef TOWN_SCENE_MOTION_COORDINATE_ENTRIES_H
#define TOWN_SCENE_MOTION_COORDINATE_ENTRIES_H

#include "common.h"
#include "shared/dungeon_item_entries.h"

DungeonItemEntry *copy_and_terminate_coordinate_entries(DungeonItemEntry *buffer);

extern DungeonItemEntry coordinate_entry_list_header;

#endif
