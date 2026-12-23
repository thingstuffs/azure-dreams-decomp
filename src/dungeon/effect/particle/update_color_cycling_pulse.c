#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/effect/particle.h"
#include "shared/sprite_frame_state.h"




/* Pulse the color through three phases and mark the effect finished when its timer expires. */
void update_color_cycling_pulse(ColorCyclingPulseBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s16 phase;
    s16 remaining;
    s32 red;
    s32 green;
    s32 blue;

    sprite->flags &= ~SPRITE_HIDDEN;
    body->ticks_remaining--;
    body->phase_index++;
    if (body->phase_index == 3) {
        body->phase_index = 0;
    }
    blue = 0x30;
    green = blue;
    phase = body->phase_index;
    red = 0x30;
    if (phase == 0) {
        red = 0x54;
    }
    if (phase == 1) {
        green = 0x54;
    }
    if (phase == 2) {
        blue = 0x54;
    }
    remaining = body->ticks_remaining;
    if (remaining < 0x14) {
        sprite->color.c.r = (red * remaining) / 20;
        sprite->color.c.g = (green * body->ticks_remaining) / 20;
        sprite->color.c.b = (blue * body->ticks_remaining) / 20;
    } else {
        sprite->color.c.r = (red * (0x1E - remaining)) / 10;
        sprite->color.c.g = (green * (0x1E - body->ticks_remaining)) / 10;
        sprite->color.c.b = (blue * (0x1E - body->ticks_remaining)) / 10;
    }
    if (body->ticks_remaining <= 0) {
        NODE_HEADER(body)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
