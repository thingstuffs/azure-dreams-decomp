/* Effect motion with a decaying delta and a timed color fade. */
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/effect/shade.h"

#include "dungeon/effect/expiring_sprite_effect_g00370.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/shade_callbacks_api.h"

/* Adds the current velocity to the position and reduces the velocity to three quarters. */
static __inline__ void decay_step(ObjectPosition *motion)
{
    motion->z.v += motion->velocity_z.v;
    motion->velocity_z.v = motion->velocity_z.v * 3 / 4;
}

/* Advance the state with a decaying delta and fade the effect color until its timer expires. */

void advance_decaying_effect_state(SpriteDecayState *effect, ObjectPosition *position)
{
    s16 frames_left;

    decay_step(position);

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
    if ((s16)frames_left <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}
