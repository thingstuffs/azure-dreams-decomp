#include "common.h"
#include "shared/entity_objects.h"
#include "engine/object.h"
#include "sdk/libc.h"
#include "town/map.h"
#include "town/map/object_callback.h"

/* When the flag is set and the player is inside the inner rectangle, request the sequence and switch to checking
 * for exit. */
s32 trigger_effect_when_in_range(TownRangeEntry *entry) {
    s32 y_gap;
    s32 offset_x;
    TownRangeCallback callback;
    s16 distance_x;
    s16 distance_y;

    offset_x = entry->x - view_reference_entity.x.w.i;
    distance_x = abs(offset_x);
    distance_y = abs(entry->y - view_reference_entity.y.w.i);
    if (test_resident_bitmap_bit(entry->required_flag) != 0) {
        if (entry->inner_range_x >= distance_x) {
            y_gap = distance_y;
            if (entry->inner_range_y >= y_gap) {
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
