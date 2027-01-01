#include "common.h"
#include "dungeon/data.h"
#include "dungeon/effect/emission_data.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/effect/particle.h"
#include "shared/object_flags.h"
#include "shared/object_node_flags.h"

/* Pick a new random speed every fourth tick and stop on the tick before, fade
 * the color, and flag the particle when its lifetime ends. */
void update_jittering_fading_particle(FadingMotionParticleBody *effect,
                                      ObjectPosition *position,
                                      SpriteFrameState *sprite) {
    switch (effect->remaining_ticks & 7) {
    case 0:
    case 4:
        position->velocity_x.v = ((effects_rand_resident() & 0x3FFF) - 0x2000) << 5;
        position->velocity_y.v = ((effects_rand_resident() & 0x3FFF) - 0x2000) << 5;
        break;
    case 3:
    case 7:
        position->velocity_y.v = 0;
        position->velocity_x.v = 0;
        break;
    case 1:
    case 2:
    case 5:
    case 6:
        break;
    }
    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;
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
