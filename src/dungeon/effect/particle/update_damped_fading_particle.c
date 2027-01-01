#include "common.h"
#include "dungeon/data.h"
#include "dungeon/effect/emission_data.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/effect/particle.h"
#include "shared/object_flags.h"
#include "shared/object_node_flags.h"

/* Move the particle, halve its speed, fade its color, and flag it when its
 * lifetime ends. */
void update_damped_fading_particle(FadingMotionParticleBody *effect,
                                   ObjectPosition *position,
                                   SpriteFrameState *sprite) {
    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;
    position->velocity_x.v /= 2;
    position->velocity_y.v /= 2;
    position->velocity_z.v /= 2;
    sprite->color.c.r =
        effect->color.c.r * effect->remaining_ticks / effect->initial_ticks;
    sprite->color.c.g =
        effect->color.c.g * effect->remaining_ticks / effect->initial_ticks;
    sprite->color.c.b =
        effect->color.c.b * effect->remaining_ticks / effect->initial_ticks;
    if (--effect->remaining_ticks <= 0) {
        u16 *flag_word = &NODE_HEADER(effect)->flags;

        *flag_word |= NODE_REMOVE;
        particle_object_flags |= OBJECT_REMOVE_PENDING;
    }
}
