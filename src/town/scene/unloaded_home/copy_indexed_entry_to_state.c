#include "common.h"
#include "town/scene/home_value_records.h"
#include "town/scene/indexed_values_data.h"
#include "town/scene/state_data.h"

/* Set the second spawn's callback and offsets, then return the complete list. */
TownSpawnEntry *set_spawn_callback_and_offsets_by_index(s32 entry_index) {
    TownSpawnEntry *spawn_entries = scene_copied_entry_state;
    TownIndexedValueRecord *entries = town_indexed_values;
    TownIndexedValueRecord *entry = &entries[entry_index];
    const TownSpawnOffset *offset;

    spawn_entries[1].callback.word = entry->callback_id;
    offset = &scene_copied_entry_pairs[entry_index];
    spawn_entries[1].x_offset = offset->x;
    spawn_entries[1].y_offset = offset->y;
    return spawn_entries;
}
