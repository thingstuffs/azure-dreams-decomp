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
void *create_moving_fading_particle(ObjectPosition *origin, s16 angle, s16 radius, s16 height_offset, ObjectNodeHeader **allocation_head) {
    s16 height;
    s16 limit;
    u16 slot_index;
    u16 origin_x;
    u16 origin_z;
    u16 origin_y;
    RotatingQuadVertex *position_slot;
    RotatingQuadVertex *position_table;
    ObjectPosition *positions;
    ObjectNodeHeader *object;
    RotatingQuadVertex *paired_slot;
    GradientLineParticleBody *object_data;

    object = allocate_list_node(0x202, allocation_head);
    if (object != 0) {
        object->update_callback = emit_particle_then_wait_for_path_release;
        register_node(object, queue_shaded_line_chain);
        positions = object->position;
        positions->x.w.i = ((u16)(origin->x.w.i)) + ((s32) (rcos(angle) * radius) >> 0xF);
        positions->y.w.i = ((u16)(origin->y.w.i)) + ((s32) (rsin(angle) * radius) >> 0xF);
        height = ((u16)(origin->z.w.i)) + ((s16)height_offset >> 3);
        positions->z.w.i = height;
        limit = particle_target_height->target_height;
        if (limit < height) {
            positions->z.w.i = limit;
        }
        positions->velocity_x.w.i = origin->x.w.i;
        positions->velocity_y.w.i = origin->y.w.i;
        positions->velocity_z.w.i = origin->z.w.i;
        object_data = (void *) 0x40E020;
        (*(void **)((u8 *)(object->sprite) + 0xC)) = object_data;
        slot_index = (u16)particle_quad_count;
        object_data = NODE_BODY(object);
        object_data->angle = angle;
        object_data->height_offset = height_offset;
        object_data->radius = radius;
        object_data->slot = slot_index;
        if ((s16) slot_index < 0x71) {
            position_table = particle_quad_vertices;
            position_slot = &position_table[(s16) slot_index];
            origin_x = positions->velocity_x.w.i;
            paired_slot = &position_table[(u32)((s16)slot_index + 16)];
            position_slot->xy.parts.x = origin_x;
            paired_slot->xy.parts.x = origin_x;
            origin_y = positions->velocity_y.w.i;
            position_slot->xy.parts.y = origin_y;
            paired_slot->xy.parts.y = origin_y;
            origin_z = positions->velocity_z.w.i;
            particle_quad_count = slot_index + 1;
            position_slot->z = origin_z;
            paired_slot->z = origin_z;
        }
    }
    return object;
}
