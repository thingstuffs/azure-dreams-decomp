#include "common.h"
#include "shared/entity_objects.h"
#include "sdk/libc.h"
#include "town/map.h"
#include "town/map/object_callback.h"

/* Replays the town's sound sequence when the player leaves the outer range, and arms the entry trigger again. */
s32 replay_map_sequence_on_leaving_range(TownRangeEntry *entry) {
    s16 y_distance;
    s32 x_distance;
    x_distance = abs(entry->x - view_reference_entity.x.w.i);
    y_distance = abs(entry->y - view_reference_entity.y.w.i);
    x_distance <<= 16;
    if ((entry->outer_range_x < (x_distance >> 16)) ||
        (y_distance > entry->outer_range_y)) {
        town_sd_sq_callagain();
        entry->callback = trigger_map_sequence_when_in_range;

        return 1;
    }
    return 0;
}
