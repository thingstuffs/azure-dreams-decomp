#include "shared/entity.h"
#include "dungeon/effect/motion/spawn_jittered_child_effect.h"
#include "dungeon/effect/motion.h"
#include "shared/object_node.h"
#include "dungeon/effect/mesh_callbacks_api.h"
#include "shared/dungeon_effect_views.h"


/* Creates a child effect at a random offset from its source and stores the supplied control values. */
void spawn_jittered_child_effect(
    ObjectNodeHeader *source,
    s16 field_34,
    s32 field_28,
    s16 field_52,
    s16 offset_x,
    s16 offset_y,
    s16 offset_z)
{
    u32 saved_field_28 = field_28;
    s16 saved_field_52 = field_52;
    ObjectNodeHeader *object_cursor;
    PointRecord *fields;
    s32 jitter_x;
    s32 jitter_y;
    s32 jitter_z;
    s16 bias_x;
    s16 bias_y;
    s16 bias_z;
    s16 position_x;
    s16 position_y;
    s16 position_z;
    void *init_data;
    ObjectPosition *dest_x;
    ObjectPosition *dest_y;
    ObjectPosition *dest_z;

    object_cursor = allocate_list_node(0x211, source);
    if (object_cursor != NULL) {
        object_cursor->update_callback = raise_entity_to_ground;
        jitter_x = rand() & 0x1F;
        position_x = source->position->x.w.i;
        dest_x = object_cursor->position;
        position_x += jitter_x;
        bias_x = offset_x - 0x10;
        position_x += bias_x;
        dest_x->x.w.i = (s16)position_x;

        jitter_y = rand() & 0x1F;
        position_y = source->position->y.w.i;
        dest_y = object_cursor->position;
        position_y += jitter_y;
        bias_y = offset_y - 0x10;
        position_y += bias_y;
        dest_y->y.w.i = (s16)position_y;

        jitter_z = rand();
        init_data = draw_linked_brightness_points;
        jitter_z &= 0x1F;
        position_z = source->position->z.w.i;
        fields = NODE_BODY(object_cursor);
        dest_z = object_cursor->position;
        position_z += jitter_z;
        bias_z = offset_z + 0x10;
        position_z += bias_z;
        dest_z->z.w.i = (s16)position_z;
        fields->direction = field_34;
        fields->brightness = saved_field_52;
        register_node(object_cursor, init_data);
        fields->color = saved_field_28;
    }
}
