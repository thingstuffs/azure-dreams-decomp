/* LaSleep leaves falling points along the orb's path and scatters sprites around the target. */
#include "engine/node/registration.h"
#include "shared/object_node.h"
#include "dungeon/spell/lasleep/orb_trail_and_scatter.h"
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

void fall_and_fade_rectangle_point(PointRecord *point, ObjectPosition *position) {
    pulsing_orb_part_updated = 1;
    if (position->z.w.i < sample_terrain_surface_height(position->x.w.i, position->y.w.i, position->z.w.i + 2)) {
        position->z.v += 0x20000 + (rand() & 0xFFF);
    }
    point->brightness -= 8;
    if (point->brightness <= 0) {
        NODE_MARK_REMOVE(point);
    }
}

/* Creates a linked particle at a jittered source offset with the supplied direction, color, and initial brightness. */
void spawn_linked_effect_particle(ObjectNodeHeader *owner, s32 direction, s32 color, s32 brightness, s16 dx, s16 dy,
                                  s16 dz) {
    ObjectNodeHeader *node = alloc_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &owner->next);
    PointRecord *point;
    if (node != NULL) {
        node->update_callback = fall_and_fade_rectangle_point;
        /* BYTES: Read only the signed 16-bit integer half of the source X before adding jitter and the offset. */
        (*(ParticleVector **)&node->position)->x = owner->position->x.w.i + (rand() & 31) + (dx - 16);
        /* BYTES: Read only the signed 16-bit integer half of the source Y before adding jitter and the offset. */
        (*(ParticleVector **)&node->position)->y = owner->position->y.w.i + (rand() & 31) + (dy - 16);
        /* BYTES: Read only the signed 16-bit integer half of the source Z before adding jitter and the offset. */
        (*(ParticleVector **)&node->position)->z = owner->position->z.w.i + (rand() & 31) + (dz - 16);
        point = NODE_BODY(node);
        point->direction = direction;
        point->brightness = brightness;
        register_node(node, draw_linked_brightness_points);
        point->color = color;
    }
}
