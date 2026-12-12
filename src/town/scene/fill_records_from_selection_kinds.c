#include "common.h"
#include "town/scene/indexed_values_data.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/home_value_records.h"

/* This call passes the matched row and index as additional arguments.
 * The destination helper itself reads only the first two arguments. */
void copy_town_record_pair_fields();

/* Dispatches each record to the first matching kind-table entry. */
void fill_records_from_selection_kinds(TownSpawnEntry *records, TownSpawnOffset **value_sets) {
    TownIndexedValueRecord *kind_entry;
    s32 record_kind;
    TownSpawnOffset *values_base;
    TownServiceTable *context;
    s32 slot_index;
    TownSpawnEntry *record;
    s32 next_status;

    context = town_scene_root->services;
    values_base = value_sets[context->callback_2D4(0)];
    for (record = records; (record->flags & 0xC0) != 0x80; record++) {
        for (slot_index = 1; slot_index < 8; slot_index++) {
            kind_entry = &town_selection_records[slot_index];
            next_status = kind_entry->value;
            record_kind = record->callback_id;
            if ((next_status == record_kind) || ((next_status == 6) && (record_kind == 0x64))) {
                copy_town_record_pair_fields(record, values_base + slot_index, kind_entry, slot_index);
                break;
            }
        }
    }
}
