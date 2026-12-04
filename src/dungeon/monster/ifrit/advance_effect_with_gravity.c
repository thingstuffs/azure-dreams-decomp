#include "common.h"
#include "shared/object_flags.h"

#include "dungeon/monster/ifrit.h"
#include "shared/object_node.h"

/* Advance motion and set completion flags when the countdown expires. */
void advance_effect_with_gravity(IfritStripEffectBody *motion) {
    IfritStripEffectBody *data = motion;
    u16 ticks_left;

    data->profile_peak.v += data->profile_velocity;
    data->profile_velocity += data->profile_accel;
    data->profile_accel += 0xFFFF4000;
    data->pinch_offset.v += 0x10000;
    ticks_left = data->remaining_ticks - 1;
    data->remaining_ticks = ticks_left;
    if ((ticks_left << 16) <= 0) {
        NODE_HEADER(data)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
