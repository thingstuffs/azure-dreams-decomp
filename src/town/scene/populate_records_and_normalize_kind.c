#include "town/scene/home_value_records.h"
#include "town/scene/home_spawn_data.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/scene/record_actions.h"
#include "town/data.h"

/* Populate town records and conditionally change the first kind-11 record to kind 10. */
TownSpawnEntry *populate_records_and_normalize_kind(void)
{
    s32 index;
    TownSpawnOffset **source_table = home_record_list_spawn_offsets;
    u8 **value_table = home_record_list_facing_indices;
    TownSpawnOffset *source;
    u8 *values;

    source = source_table[town_scene_root->services->callback_2D4(0)];
    index = 0;
    values = value_table[town_scene_root->services->callback_2D4(index)];
    if (((((TownSpawnEntry *)((s32)(index * sizeof(TownSpawnEntry)) + (long)scene_record_list)))->flags & 0xC0) != 0x80) {
        register s32 next_addr_or_end;
        u8 value_or_flags;
        s32 record_flags;
        TownSpawnEntry *record;

        do {
            TownSpawnOffset *copy_source = source + index;
            TownSpawnEntry *write_record;

            record = &scene_record_list[index];
            copy_town_record_pair_fields(record, copy_source);
            write_record = (TownSpawnEntry *)((s32)(index * sizeof(TownSpawnEntry)) + (long)scene_record_list);
            value_or_flags = values[index];
            write_record->facing_index = value_or_flags;
            index++;
            next_addr_or_end = (s32)(index * sizeof(TownSpawnEntry)) + (s32)scene_record_list;
            value_or_flags = ((TownSpawnEntry *)next_addr_or_end)->flags;
            next_addr_or_end = 128;
            record_flags = value_or_flags;
            record_flags &= 0xC0;
        } while (record_flags != next_addr_or_end);
    }
    if ((scene_record_list->flags & 0xC0) != 0x80) {
        s32 scan_index = 0;
        s32 end_flags;

        for (;;) {
            TownSpawnEntry *record = (TownSpawnEntry *)((s32)(scan_index * sizeof(TownSpawnEntry)) + (long)scene_record_list);
            if (record->callback_id == 11) {
                end_flags = 128;
                if (apply_stored_value_17974() != 0)
                    break;
                ((TownSpawnEntry *)((s32)(scan_index * sizeof(TownSpawnEntry)) + (long)scene_record_list))->callback_id = 10;
                break;
            } else {
                end_flags = 128;
            }
            scan_index++;
            record = (TownSpawnEntry *)((s32)(scan_index * sizeof(TownSpawnEntry)) + (long)scene_record_list);
            if ((record->flags & 0xC0) == end_flags)
                break;
        }
    }
    return scene_record_list;
}
