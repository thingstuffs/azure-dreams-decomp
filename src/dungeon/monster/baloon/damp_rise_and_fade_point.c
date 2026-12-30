/* Effect motion with a decaying delta and a timed color fade. */
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/effect/shade.h"

#include "dungeon/monster/baloon/teleport_ring_and_rising_points.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/shade_callbacks_api.h"

/* Moves z by its velocity and keeps three quarters of that velocity. */
static __inline__ void move_z_and_damp_velocity(ObjectPosition *motion)
{
    motion->z.v += motion->velocity_z.v;
    motion->velocity_z.v = motion->velocity_z.v * 3 / 4;
}

/* Move the rising point and cut its vertical speed to three quarters each tick. Fade its original color in
 * proportion to remaining life and remove it at expiry. */

void damp_rise_and_fade_point(SpriteDecayState *effect, ObjectPosition *position)
{
    s16 frames_left;

    move_z_and_damp_velocity(position);

    effect->faded.c.r =
        (effect->initial.c.r * effect->life) /
        effect->initial_life;
    effect->faded.c.g =
        (effect->initial.c.g * effect->life) /
        effect->initial_life;
    effect->faded.c.b =
        (effect->initial.c.b * effect->life) /
        effect->initial_life;

    frames_left = --effect->life;
    effect->display.word = effect->faded.word;
    if (frames_left <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}
