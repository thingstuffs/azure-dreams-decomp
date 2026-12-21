#ifndef SHARED_TOWN_DISPATCH_DATA_H
#define SHARED_TOWN_DISPATCH_DATA_H

#include "shared/dungeon_item_entries.h"

/* The shop initializes a four-byte header followed by a terminated list.
 * The alternate registration path clears the full buffer before filling it. */
typedef struct TownFlaggedSceneEntryTable {
    DungeonItemEntry entries[64]; /* entry zero is the header */
} TownFlaggedSceneEntryTable;

extern TownFlaggedSceneEntryTable weapon_shop_registered_scene_entries;

#endif
