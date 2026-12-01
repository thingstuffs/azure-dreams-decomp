#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/particle/landing_sparks.h"


/* Advance effect motion, copy its color, and flag expiration when its lifetime ends. */
void tick_colored_linear_effect(ColoredLinearParticleBody *effect, ObjectPosition *motion)
{
    u16 life_left;

    motion->x.v = motion->x.v + motion->velocity_x.v;
    motion->y.v = motion->y.v + motion->velocity_y.v;
    motion->z.v = motion->z.v + motion->velocity_z.v;
    effect->current_color.c.r = effect->launch_color.c.r;
    effect->current_color.c.g = effect->launch_color.c.g;
    effect->current_color.c.b = effect->launch_color.c.b;
    life_left = effect->ticks_remaining - 1;
    effect->ticks_remaining = life_left;
    effect->display_color = effect->current_color.word;
    if ((life_left << 0x10) <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
