#ifndef SHARED_TOWN_EVENT_BUFFER_H
#define SHARED_TOWN_EVENT_BUFFER_H

#include "shared/dungeon_item_entries.h"

/* Both event builders write a leading entry, goods and a terminator.
 * The transaction mode determines whether to skip the first entry. */
extern DungeonItemEntry town_event_records[];

#endif
