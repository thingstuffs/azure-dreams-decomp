/* Effect motion with a decaying delta and a timed color fade. */
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/effect/shade.h"

#include "dungeon/effect/expiring_sprite_effect_g00370.h"
#include "dungeon/effect/sprite.h"

/* Adds the current velocity to the position and reduces the velocity to three quarters. */
static __inline__ void decay_step(ObjectPosition *s)
{
    s->z.v += s->velocity_z.v;
    s->velocity_z.v = s->velocity_z.v * 3 / 4;
}

/* Advance the state with a decaying delta and fade the effect color until its timer expires. */
#include "dungeon/effect/shade_callbacks_api.h"

void advance_decaying_effect_state(SpriteDecayState *effect, ObjectPosition *state_data)
{
    s16 frames_left;

    decay_step(state_data);

    effect->faded.c.r =
        (effect->initial.c.r * effect->life) /
        effect->initial_life;
    effect->faded.c.g =
        (effect->initial.c.g * effect->life) /
        effect->initial_life;
    effect->faded.c.b =
        (effect->initial.c.b * effect->life) /
        effect->initial_life;

    frames_left = effect->life - 1;
    effect->life = frames_left;
    effect->display.word = effect->faded.word;
    if ((frames_left << 16) <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
