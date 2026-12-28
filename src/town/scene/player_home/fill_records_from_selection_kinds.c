#include "common.h"
#include "town/scene.h"
#include "town/scene/indexed_values_data.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/home_value_records.h"

/* Dispatches each record to the first matching kind-table entry. */
void fill_records_from_selection_kinds(TownSpawnEntry *records, TownSpawnOffset **value_sets) {
    TownIndexedValueRecord *kind_entry;
    TownSpawnOffset *values_base;
    TownServiceTable *context;
    s32 slot_index;
    TownSpawnEntry *record;

    context = town_scene_root->services;
    values_base = value_sets[context->get_player_homerank(0)];
    for (record = records; (record->flags & TOWN_SPAWN_END_MASK) != TOWN_SPAWN_LIST_END; record++) {
        for (slot_index = 1; slot_index < 8; slot_index++) {
            kind_entry = &town_selection_records[slot_index];
            if (kind_entry->callback_id == record->callback.word) {
                copy_spawn_xy_offsets(record, values_base + slot_index);
                break;
            }
            if (kind_entry->callback_id == 6 && record->callback.word == 0x64) {
                copy_spawn_xy_offsets(record, values_base + slot_index);
                break;
            }
        }
    }
}
