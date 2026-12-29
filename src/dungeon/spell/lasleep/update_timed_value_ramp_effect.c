#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/particle/get_a_random_sign_either.h"

/* OrbChildEffect.row_count limits how many wave amplitudes increase on each update. */
enum OrbRampLimit {
    ORB_RAMP_ACTIVE_MAX = 32, /* At most this many rows gain amplitude each update */
    ORB_RAMP_FIRST_EXCESS = 33, /* Clamp the count when the next row would exceed the active range */
};

/*
 * Counts down the effect lifetime, advances an eight-step byte pattern, and grows a value trail up
 * to 32 entries. Increases trail values by two each update and flags removal when the timer
 * reaches zero.
 */
void update_timed_value_ramp_effect(OrbChildEffect *effect)
{
    s32 value_index;

    pulsing_orb_part_updated = ORB_PART_UPDATED; effect->ticks--;
    effect->wave_phase += 200;
    effect->interval++;
    if (effect->interval >= 2) {
        effect->interval = 0;
        effect->row_count++;
    }
    if (effect->row_count >= ORB_RAMP_FIRST_EXCESS) {
        effect->row_count = ORB_RAMP_ACTIVE_MAX;
    }

    value_index = 0;
    while (value_index < effect->row_count) {
        effect->row_amplitudes[value_index] += 2;
        value_index++;
    }

    switch (effect->frame) {
    case ORB_CELL_TOP_LEFT:
    case ORB_CELL_TOP_INNER_LEFT:
    case ORB_CELL_TOP_INNER_RIGHT:
    case ORB_CELL_LOWER_LEFT:
    case ORB_CELL_LOWER_INNER_LEFT:
    case ORB_CELL_LOWER_INNER_RIGHT:
        effect->frame++;
        effect->parts[0].rect.u0 += 0x10;
        break;
    case ORB_CELL_TOP_RIGHT:
        effect->frame++;
        effect->parts[0].rect.u0 -= 0x30;
        effect->parts[0].rect.v0 += 0x20;
        break;
    case ORB_CELL_LOWER_RIGHT:
        effect->parts[0].rect.u0 -= 0x30;
        effect->parts[0].rect.v0 -= 0x20;
        effect->frame = ORB_CELL_TOP_LEFT;
        break;
    }

    if (effect->ticks <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}
