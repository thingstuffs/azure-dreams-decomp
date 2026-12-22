#ifndef TOWN_PERSON_PERSON_RECORD_HISTORY_G00592_H
#define TOWN_PERSON_PERSON_RECORD_HISTORY_G00592_H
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

extern s16 D_800834C8;

extern TownPositionHistoryEntry town_position_history[8];
/* Functions defined in this file. */
#include "town/person.h"
void copy_history_entry_heading(struct TownObjectRecord *object, s32 entry_index);

#endif
