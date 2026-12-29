#include "dungeon/actor/salam_particles.h"
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/level.h"
#include "dungeon/actor/motion.h"


/* Damp horizontal speed and apply gravity while above the sampled limit. Cap z at 0x400 when reached and remove the
 * particle when its lifetime runs out. */
void advance_particle_motion_with_floor_collision(SalamParticleBody *particle, ObjectPosition *motion) {
    s16 floor_height;

    floor_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i, motion->z.w.i + 2);
    if (motion->z.w.i < floor_height) {
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        motion->velocity_x.v -= motion->velocity_x.v >> 2;
        motion->velocity_y.v -= motion->velocity_y.v >> 2;
        motion->velocity_z.v += WORLD_UNITS(1) / 2;
    } else {
        motion->z.w.i = floor_height;
    }
    particle->lifetime -= 8;
    if (particle->lifetime <= 0) {
        NODE_MARK_REMOVE(particle);
    }
}
