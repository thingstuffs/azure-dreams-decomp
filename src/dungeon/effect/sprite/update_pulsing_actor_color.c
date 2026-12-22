#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "sdk/libgte.h"
#include "dungeon/effect/sprite.h"

#include "dungeon/effect/sprite/beldo_pulse_data.h"

/* Pulses the actor color, then fades it out and marks completion. */
void update_pulsing_actor_color(FixedTileEffectIfAvailableBody *state_data, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s16 fade_ticks;
    s16 pulse;
    s16 pulse_color;
    u8 fade_color;

    if (state_data->phase == 0) {
        pulse = rsin(state_data->angle << 7) >> 6;
        pulse_color = pulse + 0x80;
        pulse = (s16)pulse >> 1;
        pulse_color += pulse;
        sprite->color.c.g = pulse_color;
        sprite->color.c.b = pulse_color;
        sprite->color.c.r = pulse_color;
        if (beldo_pulse_fade_trigger != 0) {
            state_data->fade_ticks = 0x20;
            state_data->phase++;
        }
    } else {
        fade_color = sprite->color.c.r;
        fade_color -= (s32) fade_color / state_data->fade_ticks;
        sprite->color.c.r = fade_color;
        sprite->color.c.g = fade_color;
        sprite->color.c.b = fade_color;
        state_data->fade_ticks--;
        if ((s16)state_data->fade_ticks <= 0) {
            NODE_MARK_REMOVE(state_data);
        }
    }
    sprite->angle_z += 0x40;
    state_data->angle++;
}
