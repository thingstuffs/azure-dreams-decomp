#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/effect/sprite.h"



/* Advances the effect timer and updates its interpolated and cycling values. */
void update_ramping_color_effect(OffsetColorEffectBody *effect, ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    s16 phase;
    s32 cycle_value;
    s32 scaled_step;
    u16 tick;
    s32 ticks;
    u32 scaled_value;
    u32 product;
    FacingTravelSpell *owner;

    owner = effect->owner;
    owner->active_child_count = owner->active_child_count + 1;
    tick = effect->elapsed_ticks + 1;
    effect->elapsed_ticks = tick;
    ticks = (s16)tick;
    scaled_step = effect->max_extent << 0xB;
    if (ticks >= 0x20) {
        product = (0x40 - ticks) * scaled_step;
        scaled_value = product >> 0x10;
    } else {
        product = ticks * scaled_step;
        scaled_value = product >> 0x10;
    }

    effect->extent = scaled_value;
    phase = effect->elapsed_ticks;
    if (phase >= 0x40) {
        NODE_HEADER(effect)->flags |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }
    if (phase < 0x10) {
        effect->brightness = effect->elapsed_ticks << 3;
    } else if (phase < 0x30) {
        effect->brightness = 0x80;
    } else {
        effect->brightness = -0x80 - ((phase - 0x30) * 8);
    }

    phase = effect->elapsed_ticks % 4;
    switch (phase) {
    case 0:
        cycle_value = 0x7DCF;
        break;
    case 1:
        cycle_value = 0x7E00;
        break;
    case 2:
        cycle_value = 0x7E01;
        break;
    case 3:
        cycle_value = 0x7E02;
        break;
    default:
        return;
    }
    effect->clut = cycle_value;
}
