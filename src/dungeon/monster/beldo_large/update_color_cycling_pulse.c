#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/effect/particle.h"
#include "shared/sprite_frame_state.h"

/* Values of ColorCyclingPulseBody.phase_index. */
enum PulseChannel {
    PULSE_CHANNEL_RED = 0, /* Emphasize red as the pulse wraps from blue, scaling all channels by lifetime */
    PULSE_CHANNEL_GREEN = 1, /* Emphasize green on the first update and every third update thereafter */
    PULSE_CHANNEL_BLUE = 2, /* Emphasize blue after green, scaling the pulse as it brightens and fades */
    /* Wrap to red as soon as the counter reaches three, before choosing the bright channel */
    PULSE_CHANNEL_COUNT = 3,
};

/* Pulse the color through three phases and mark the effect finished when its timer expires. */
void update_color_cycling_pulse(ColorCyclingPulseBody *body, ObjectPosition *unused_position,
                                SpriteFrameState *sprite) {
    s16 phase;
    s16 remaining;
    s32 red;
    s32 green;
    s32 blue;

    sprite->flags &= ~SPRITE_HIDDEN;
    body->ticks_remaining--;
    body->phase_index++;
    if (body->phase_index == PULSE_CHANNEL_COUNT) {
        body->phase_index = PULSE_CHANNEL_RED;
    }
    blue = 0x30;
    green = blue;
    phase = body->phase_index;
    red = 0x30;
    if (phase == PULSE_CHANNEL_RED) {
        red = 0x54;
    }
    if (phase == PULSE_CHANNEL_GREEN) {
        green = 0x54;
    }
    if (phase == PULSE_CHANNEL_BLUE) {
        blue = 0x54;
    }
    remaining = body->ticks_remaining;
    if (remaining < 20) {
        sprite->color.c.r = (red * remaining) / 20;
        sprite->color.c.g = (green * body->ticks_remaining) / 20;
        sprite->color.c.b = (blue * body->ticks_remaining) / 20;
    } else {
        sprite->color.c.r = (red * (30 - remaining)) / 10;
        sprite->color.c.g = (green * (30 - body->ticks_remaining)) / 10;
        sprite->color.c.b = (blue * (30 - body->ticks_remaining)) / 10;
    }
    if (body->ticks_remaining <= 0) {
        NODE_MARK_REMOVE(body);
    }
}
