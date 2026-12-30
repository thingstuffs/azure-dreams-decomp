#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/effect/shade.h"
#include "shared/object_node.h"
#include "dungeon/effect/particle/spell_particles.h"

/* Advance and damp effect motion, fade its colors, and flag expiration. */
void update_damped_effect_motion_and_fade(DampedFadeBody *effect, ObjectPosition *motion) {
    s16 ticks_left;

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    motion->velocity_x.v /= 2;
    motion->velocity_y.v /= 2;
    motion->velocity_z.v /= 2;

    effect->current.c.r = (effect->base_color.c.r * effect->remaining) /
                          effect->total;
    effect->current.c.g = (effect->base_color.c.g * effect->remaining) /
                          effect->total;
    effect->current.c.b = (effect->base_color.c.b * effect->remaining) /
                          effect->total;

    ticks_left = --effect->remaining;
    effect->color = effect->current.word;
    if (ticks_left <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}
