#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "sdk/libgte.h"
#include "dungeon/effect/sprite.h"

#include "dungeon/effect/sprite/beldo_pulse_data.h"

/* The sprite spins throughout. When beldo_pulse_fade_trigger is set, the effect stops pulsing, fades the sprite and
 * removes it. */
void pulse_and_fade_fixed_tile_effect(FixedTileEffectIfAvailableBody *body, ObjectPosition *unused_position,
                                      SpriteFrameState *sprite) {
    s16 pulse;
    s16 pulse_color;
    u8 fade_color;

    if (body->phase == FIXED_TILE_PULSE) {
        pulse = rsin(body->angle << 7) >> 6;
        pulse_color = pulse + COLOR_NEUTRAL_LEVEL;
        pulse >>= 1;
        pulse_color += pulse;
        sprite->color.c.g = pulse_color;
        sprite->color.c.b = pulse_color;
        sprite->color.c.r = pulse_color;
        if (beldo_pulse_fade_trigger != 0) {
            body->fade_ticks = 32;
            body->phase++;
        }
    } else {
        fade_color = sprite->color.c.r;
        fade_color -= fade_color / body->fade_ticks;
        sprite->color.c.r = fade_color;
        sprite->color.c.g = fade_color;
        sprite->color.c.b = fade_color;
        body->fade_ticks--;
        if (body->fade_ticks <= 0) {
            NODE_MARK_REMOVE(body);
        }
    }
    sprite->angle_z += 0x40;
    body->angle++;
}
