#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/particle/get_a_random_sign_either.h"

/*
 * Counts down the effect lifetime, advances an eight-step byte pattern, and grows a value trail up
 * to 32 entries. Increases trail values by two each update and flags removal when the timer
 * reaches zero.
 */
void update_timed_value_ramp_effect(OrbChildEffect *effect)
{
    s32 value_index;

    pulsing_orb_part_updated = 1; effect->ticks--;
    effect->wave_phase += 200;
    effect->interval++;
    if (effect->interval >= 2) {
        effect->interval = 0;
        effect->row_count++;
    }
    if (effect->row_count >= 33) {
        effect->row_count = 32;
    }

    value_index = 0;
    while (value_index < effect->row_count) {
        effect->row_amplitudes[value_index] += 2;
        value_index++;
    }

    switch (effect->frame) {
    case 0:
    case 1:
    case 2:
    case 4:
    case 5:
    case 6:
        effect->frame++;
        effect->parts[0].u0 += 0x10;
        break;
    case 3:
        effect->frame++;
        effect->parts[0].u0 -= 0x30;
        effect->parts[0].v0 += 0x20;
        break;
    case 7:
        effect->parts[0].u0 -= 0x30;
        effect->parts[0].v0 -= 0x20;
        effect->frame = 0;
        break;
    }

    if (effect->ticks <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}
