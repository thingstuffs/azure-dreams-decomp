#include "common.h"
#include "shared/entity_objects.h"
#include "engine/object.h"
#include "sdk/libc.h"
#include "town/map.h"
#include "town/map/object_callback.h"

/* Applies an eligible nearby object's effects and updates its callback. */
s32 trigger_effect_when_in_range(TownRangeEntry *entry) {
    s32 coord_value_3;
    s32 offset_x;
    TownRangeCallback callback;
    s16 distance_x;
    s16 distance_z;

    offset_x = entry->x - view_reference_entity.x.w.i;
    distance_x = abs(offset_x);
    distance_z = abs(entry->y - view_reference_entity.y.w.i);
    if (test_resident_bitmap_bit(entry->required_flag) != 0) {
        if (entry->inner_range_x >= distance_x) {
            coord_value_3 = distance_z;
            if (entry->inner_range_y >= coord_value_3) {
                tw_sd_sq_ld_call(entry->stream_index, entry->sequence_command);
                callback = replay_map_sequence_on_leaving_range;
                entry->callback = callback;
                return 1;
            }
        }
        return 0;
    }
    return 0;
}
