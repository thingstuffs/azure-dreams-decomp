#ifndef TOWN_SCENE_HOME_VALUE_RECORDS_H
#define TOWN_SCENE_HOME_VALUE_RECORDS_H

#include "common.h"
#include "town/map/variant_data.h"

/* Each scene selection supplies a pair for the last two fields of a spawn entry. */
typedef struct TownSpawnOffset {
    u16 x;
    u16 y;
} TownSpawnOffset;

void fill_records_from_selection_kinds(TownSpawnEntry *records, TownSpawnOffset **value_sets);

extern TownSpawnEntry D_80017BD8[];

extern TownSpawnEntry scene_copied_entry_state[5];
extern const TownSpawnOffset scene_copied_entry_pairs[8];

#endif
