#include "common.h"
#include "shared/entity_objects.h"
#include "sdk/libc.h"
#include "town/map.h"
#include "town/map/object_callback.h"

/* Switches the object callback when its distance from the global position exceeds either limit. */
s32 switch_callback_beyond_distance_limit(TownRangeEntry *entry) {
    s32 y_distance;
    s32 x_distance;
    s32 axis_delta;

    x_distance = abs(entry->x - view_reference_entity.x.w.i);
    y_distance = abs(entry->y - view_reference_entity.y.w.i);
    x_distance = (s32)((u32)x_distance << 16);
    if ((entry->outer_range_x < (x_distance >> 16)) ||
        ((s16)y_distance > entry->outer_range_y)) {
        town_sd_sq_callagain();
        entry->callback = trigger_effect_when_in_range;

        return 1;
    }
    return 0;
}

