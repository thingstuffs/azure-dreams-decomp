#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/dungeon_moving_views.h"
#include "common.h"
#include "sdk/libgte.h"
#include "dungeon/effect.h"
#include "dungeon/effect/shade/row_quad_colors.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/data.h"
#include "dungeon/effect/shade.h"

/* Creates a green line from the origin outward at the given angle, its far end not below the target height, and
 * stores the origin in the quad vertices of its slot while there is room. */
ObjectNodeHeader *create_radial_shaded_line_segment(ObjectPosition *origin, s16 angle, s16 radius, s16 height_offset,
                                                    ObjectNodeHeader **allocation_head) {
    s16 height;
    s16 limit;
    s16 slot_index;
    ObjectPosition *positions;
    ObjectNodeHeader *object;
    GradientLineParticleBody *color_or_particle;
    u32 *color;

    object = alloc_list_node(NODE_SPRITE | NODE_EVICTABLE, allocation_head);
    if (object != NULL) {
        object->update_callback = emit_particle_then_wait_for_path_release;
        register_node(object, queue_shaded_line_chain);
        positions = object->position;
        positions->x.w.i = origin->x.w.i + (rcos(angle) * radius >> 15);
        positions->y.w.i = origin->y.w.i + (rsin(angle) * radius >> 15);
        positions->z.w.i = height = origin->z.w.i + (height_offset >> 3);
        limit = particle_target_height->target_height;
        if (limit < height) {
            positions->z.w.i = limit;
        }
        positions->velocity_x.w.i = origin->x.w.i;
        positions->velocity_y.w.i = origin->y.w.i;
        positions->velocity_z.w.i = origin->z.w.i;
        color = &object->sprite->color.word;
        /* BYTES: The packed color and the body share one local; separate locals change the registers. */
        color_or_particle = (void *)0x40E020;
        *color = (u32)color_or_particle;
        slot_index = particle_quad_count;
        color_or_particle = NODE_BODY(object);
        color_or_particle->angle = angle;
        color_or_particle->height_offset = height_offset;
        color_or_particle->radius = radius;
        color_or_particle->slot = slot_index;
        if (slot_index < PARTICLE_GRID_QUAD_LIMIT) {
            particle_quad_vertices[slot_index + PARTICLE_GRID_COLUMNS].xy.parts.x =
                particle_quad_vertices[slot_index].xy.parts.x = positions->velocity_x.w.i;
            particle_quad_vertices[slot_index + PARTICLE_GRID_COLUMNS].xy.parts.y =
                particle_quad_vertices[slot_index].xy.parts.y = positions->velocity_y.w.i;
            particle_quad_vertices[slot_index + PARTICLE_GRID_COLUMNS].z = particle_quad_vertices[slot_index].z =
                positions->velocity_z.w.i;
            particle_quad_count = slot_index + 1;
        }
    }
    return object;
}
