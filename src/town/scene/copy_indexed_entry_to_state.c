#include "common.h"
#include "town/scene/home_value_records.h"
#include "town/scene/indexed_values_data.h"
#include "town/scene/state_data.h"

extern TownSpawnEntry scene_copied_entry_state[5];
extern const TownSpawnOffset scene_copied_entry_pairs[8];

/* Set the second spawn's callback and offsets, then return the complete list. */
TownSpawnEntry *copy_indexed_entry_to_state(s32 entry_index) {
    TownSpawnEntry *state = scene_copied_entry_state;
    TownIndexedValueRecord *entries = town_indexed_values;
    TownIndexedValueRecord *entry = &entries[entry_index];
    const TownSpawnOffset *position;

    state[1].callback_id = entry->value;
    position = &scene_copied_entry_pairs[entry_index];
    state[1].x_offset = position->x;
    state[1].y_offset = position->y;
    return state;
}
