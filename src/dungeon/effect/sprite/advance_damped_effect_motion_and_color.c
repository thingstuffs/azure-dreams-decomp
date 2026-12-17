#include "shared/object_node_flags.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/shade_callbacks_api.h"

/* Moves a particle while halving its velocity and fading its saved color over the remaining lifetime. */
void advance_damped_effect_motion_and_color(SpriteDecayState *state, ObjectPosition *motion, SpriteFrameState *unused_render)
{
    u16 remaining;

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    motion->velocity_x.v /= 2;
    motion->velocity_y.v /= 2;
    motion->velocity_z.v /= 2;
    state->faded.c.r = state->initial.c.r * state->life / state->initial_life;
    state->faded.c.g = state->initial.c.g * state->life / state->initial_life;
    state->faded.c.b = state->initial.c.b * state->life / state->initial_life;
    remaining = state->life - 1;
    state->life = remaining;
    state->display.word = state->faded.word;
    if ((s16)remaining <= 0) {
        NODE_HEADER(state)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
