#ifndef TOWN_SCENE_MOTION_COORDINATE_ENTRIES_H
#define TOWN_SCENE_MOTION_COORDINATE_ENTRIES_H

#include "common.h"
#include "shared/dungeon_item_entries.h"

DungeonItemEntry *copy_item_list_and_mark_unavailable(DungeonItemEntry *buffer);

extern DungeonItemEntry sell_list_header;

#endif
