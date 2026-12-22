#include "engine/node/registration.h"
/* Linked particle creation with jittered coordinates, color, and lifetime settings. */
#include "shared/object_node.h"
#include "dungeon/effect/particle/get_a_random_sign_either.h"
#include "shared/object_flags.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/mesh_callbacks_api.h"


/* Maps a random low bit to either -1 or 1. */
s32 random_sign(void) {
    s32 sign;

    sign = rand() & 1;
    if (sign == 0) {
        sign = -1;
    }
    return sign;
}

void lift_particle_above_terrain_and_age(PointRecord *work, ObjectPosition *position) {
    rectangle_effect_updated = 1;
    if (position->z.w.i < (s16)sample_terrain_surface_height((u16)position->x.w.i, (u16)position->y.w.i, (u16)position->z.w.i + 2)) {
        position->z.v += 0x20000 + (rand() & 0xFFF);
    }
    work->brightness = (u16)work->brightness - 8;
    if (work->brightness <= 0) {
        NODE_MARK_REMOVE(work);
    }
}

/* Creates a linked particle at a jittered source offset with the supplied direction, color, and initial brightness. */
void spawn_linked_effect_particle(ObjectNodeHeader *owner, s32 direction, s32 color, s32 brightness, s16 dx, s16 dy, s16 dz) {
    ObjectNodeHeader *node = allocate_list_node(0x211, owner);
    PointRecord *work;
    if (node != 0) {
        node->update_callback = lift_particle_above_terrain_and_age;
        /* BYTES: only the integer half of the source X is read, as an unsigned 16-bit value, as the original does. */
        (*(ParticleVector * *)&node->position)->x = owner->position->x.w.i + (rand() & 31) + (dx - 16);
        /* BYTES: only the integer half of the source Y is read, as an unsigned 16-bit value, as the original does. */
        (*(ParticleVector * *)&node->position)->y = owner->position->y.w.i + (rand() & 31) + (dy - 16);
        /* BYTES: only the integer half of the source Z is read, as an unsigned 16-bit value, as the original does. */
        (*(ParticleVector * *)&node->position)->z = owner->position->z.w.i + (rand() & 31) + (dz - 16);
        work = NODE_BODY(node);
        work->direction = direction;
        work->brightness = brightness;
        register_node(node, draw_linked_brightness_points);
        work->color = color;
    }
}
