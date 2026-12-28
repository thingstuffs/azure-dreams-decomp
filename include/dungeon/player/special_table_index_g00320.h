#ifndef DUNGEON_PLAYER_SPECIAL_TABLE_INDEX_G00320_H
#define DUNGEON_PLAYER_SPECIAL_TABLE_INDEX_G00320_H
/* Special table index shared declarations. */

#include "common.h"
#include "dungeon/player/held_item_kind_data.h"


/* Finds the inventory index of an item entry, -1 when it is not an entry of the inventory. */
s16 find_item_slot_index(DungeonItemEntry *item);
#include "dungeon/player.h"

#endif
