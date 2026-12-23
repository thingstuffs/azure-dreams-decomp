#ifndef DUNGEON_PLAYER_FAMILIAR_RECORD_H
#define DUNGEON_PLAYER_FAMILIAR_RECORD_H

#include "dungeon/player/familiar_record_entry.h"

extern FamiliarRecord familiar_record_storage[];
/* One slot per stored familiar: its entry in familiar_record_storage, or the live actor while it is deployed. */
extern void *familiar_record_slots[];

#endif
