#include "modules/dungeon_native_abi.h"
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






/* Create the moving particle with display color 0x40E020 and paired trail positions. */
void *create_radial_shaded_line_segment(ObjectPosition *origin, s16 angle, s16 radius, s16 height_offset, ObjectNodeHeader **allocation_head) {
    s16 height;
    s16 limit;
    s16 slot_index;
    ObjectPosition *positions;
    ObjectNodeHeader *object;
    GradientLineParticleBody *object_data;
    u32 *color;

    object = allocate_list_node(NODE_SPRITE | NODE_EVICTABLE, allocation_head);
    if (object != 0) {
        object->update_callback = emit_particle_then_wait_for_path_release;
        register_node(object, queue_shaded_line_chain);
        positions = object->position;
        positions->x.w.i = origin->x.w.i + (rcos(angle) * radius >> 0xF);
        positions->y.w.i = origin->y.w.i + (rsin(angle) * radius >> 0xF);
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
        object_data = (void *)0x40E020;
        *color = (u32)object_data;
        slot_index = particle_quad_count;
        object_data = NODE_BODY(object);
        object_data->angle = angle;
        object_data->height_offset = height_offset;
        object_data->radius = radius;
        object_data->slot = slot_index;
        if (slot_index < 0x71) {
            particle_quad_vertices[slot_index + 16].xy.parts.x = particle_quad_vertices[slot_index].xy.parts.x = positions->velocity_x.w.i;
            particle_quad_vertices[slot_index + 16].xy.parts.y = particle_quad_vertices[slot_index].xy.parts.y = positions->velocity_y.w.i;
            particle_quad_vertices[slot_index + 16].z = particle_quad_vertices[slot_index].z = positions->velocity_z.w.i;
            particle_quad_count = slot_index + 1;
        }
    }
    return object;
}
