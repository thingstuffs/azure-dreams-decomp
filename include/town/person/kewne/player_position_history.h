#ifndef TOWN_PERSON_KEWNE_PLAYER_POSITION_HISTORY_H
#define TOWN_PERSON_KEWNE_PLAYER_POSITION_HISTORY_H
/* Person record history. */

#include "common.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
struct TownObjectRecord;

typedef struct TownPositionHistoryEntry {
    u16 x;
    u16 y;
    u16 z;
    u16 heading;
} TownPositionHistoryEntry;

extern TownPositionHistoryEntry town_position_history[8];
#include "town/person.h"
void copy_history_entry_heading(struct TownObjectRecord *object, s32 entry_index);

#endif
