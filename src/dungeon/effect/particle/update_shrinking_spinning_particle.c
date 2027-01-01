#include "common.h"
#include "dungeon/data.h"
#include "dungeon/effect/emission_data.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/effect/particle.h"
#include "sdk/libgte_matrix.h"
#include "shared/object_flags.h"
#include "shared/object_node_flags.h"

/* Shrink and turn the particle while its color comes up, set its depth from its
 * position, and flag it when its lifetime ends. */
void update_shrinking_spinning_particle(FadingMotionParticleBody *effect,
                                        ObjectPosition *position,
                                        SpriteFrameState *sprite) {
    SVECTOR point;
    DVECTOR screen;
    s32 depth_cue;
    s32 gte_flags;

    sprite->scale_x -= 400;
    sprite->scale_y -= 400;
    sprite->angle_z += 400;
    sprite->color.c.r = effect->color.c.r *
                        (effect->initial_ticks - effect->remaining_ticks) /
                        effect->initial_ticks;
    sprite->color.c.g = effect->color.c.g *
                        (effect->initial_ticks - effect->remaining_ticks) /
                        effect->initial_ticks;
    sprite->color.c.b = effect->color.c.b *
                        (effect->initial_ticks - effect->remaining_ticks) /
                        effect->initial_ticks;
    point.vx = position->x.w.i;
    point.vy = position->y.w.i;
    point.vz = position->z.w.i;
    sprite->depth_bias =
        effects_RotTransPers(&point, &screen, &depth_cue, &gte_flags) - 8;
    if (--effect->remaining_ticks <= 0) {
        u16 *flag_word = &NODE_HEADER(effect)->flags;

        *flag_word |= NODE_REMOVE;
        particle_object_flags |= OBJECT_REMOVE_PENDING;
    }
}
