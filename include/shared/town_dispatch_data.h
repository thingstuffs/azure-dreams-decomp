#ifndef SHARED_TOWN_DISPATCH_DATA_H
#define SHARED_TOWN_DISPATCH_DATA_H

#include "shared/dungeon_item_entries.h"

/* The weapon shop writes entries 0 to 3: a four-byte header and a terminated list. The other shop buffer is cleared
 * whole before it is filled. */
typedef struct TownFlaggedSceneEntryTable {
    DungeonItemEntry entries[64]; /* entry zero is the header */
} TownFlaggedSceneEntryTable;

extern TownFlaggedSceneEntryTable weapon_shop_registered_scene_entries;

#endif
