#include "dungeon/actor/salam_particles.h"
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/level.h"
#include "dungeon/actor/motion.h"


/* Update damped motion with gravity, clamp to the floor, and flag expiration. */
void advance_particle_motion_with_floor_collision(SalamParticleBody *object, ObjectPosition *motion) {
    s16 floor_height;
    u16 lifetime;

    floor_height = sample_terrain_surface_height((u16)motion->x.w.i, (u16)motion->y.w.i, motion->z.w.i + 2);
    if (motion->z.w.i < floor_height) {
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        motion->velocity_x.v -= motion->velocity_x.v >> 2;
        motion->velocity_y.v -= motion->velocity_y.v >> 2;
        motion->velocity_z.v += 0x8000;
    } else {
        motion->z.w.i = floor_height;
    }
    lifetime = object->lifetime - 8;
    object->lifetime = lifetime;
    if ((lifetime << 16) <= 0) {
        NODE_HEADER(object)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
