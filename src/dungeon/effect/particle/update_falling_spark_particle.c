#include "common.h"
#include "dungeon/data.h"
#include "dungeon/effect/emission_data.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/effect/particle.h"
#include "shared/object_flags.h"
#include "shared/object_node_flags.h"

enum { FALL_PHASE_BRIGHTEN,
       FALL_PHASE_DROP };

/* Let the particle come up to its color where it stands, then drop it, faster
 * each tick, until it is below the height of its emitter. */
void update_falling_spark_particle(FadingMotionParticleBody *effect,
                                   ObjectPosition *position,
                                   SpriteFrameState *sprite) {
    switch (effect->fall_phase) {
    case FALL_PHASE_BRIGHTEN:
        sprite->color.c.r = effect->color.c.r *
                            (effect->initial_ticks - effect->remaining_ticks) /
                            effect->initial_ticks;
        sprite->color.c.g = effect->color.c.g *
                            (effect->initial_ticks - effect->remaining_ticks) /
                            effect->initial_ticks;
        sprite->color.c.b = effect->color.c.b *
                            (effect->initial_ticks - effect->remaining_ticks) /
                            effect->initial_ticks;
        if (--effect->remaining_ticks <= 0) {
            effect->fall_phase++;
            position->velocity_z.v = 1 << 16;
        }
        break;
    case FALL_PHASE_DROP:
        if (position->velocity_z.v < 8 << 16) {
            position->velocity_z.v += 1 << 15;
        }
        position->z.v += position->velocity_z.v;
        if (effect->origin_z < position->z.w.i) {
            u16 *flag_word = &NODE_HEADER(effect)->flags;

            *flag_word |= NODE_REMOVE;
            particle_object_flags |= OBJECT_REMOVE_PENDING;
        }
        break;
    }
}
