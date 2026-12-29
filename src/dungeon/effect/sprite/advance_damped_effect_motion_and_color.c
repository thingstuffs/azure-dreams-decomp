#include "shared/object_node_flags.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/shade_callbacks_api.h"

/* Moves a particle while halving its velocity and fading its saved color over the remaining lifetime. */
void advance_damped_effect_motion_and_color(SpriteDecayState *particle, ObjectPosition *motion, SpriteFrameState *unused_sprite)
{
    s16 remaining;

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    motion->velocity_x.v /= 2;
    motion->velocity_y.v /= 2;
    motion->velocity_z.v /= 2;
    particle->faded.c.r = particle->initial.c.r * particle->life / particle->initial_life;
    particle->faded.c.g = particle->initial.c.g * particle->life / particle->initial_life;
    particle->faded.c.b = particle->initial.c.b * particle->life / particle->initial_life;
    remaining = --particle->life;
    particle->display.word = particle->faded.word;
    if (remaining <= 0) {
        NODE_MARK_REMOVE(particle);
    }
}
