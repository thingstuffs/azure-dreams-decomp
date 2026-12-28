#include "shared/entity.h"
#include "dungeon/effect/motion/spawn_jittered_child_effect.h"
#include "dungeon/effect/motion.h"
#include "shared/object_node.h"
#include "dungeon/effect/mesh_callbacks_api.h"
#include "shared/dungeon_effect_views.h"


static inline s16 jitter_position(s16 origin, s32 sample, s16 offset, s32 bias) {
    s16 shift;

    origin += sample;
    shift = offset + bias;
    return origin + shift;
}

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
    u32 color = field_28;
    ObjectNodeHeader *object_cursor;
    PointRecord *fields;
    s32 jitter_x;
    s32 jitter_y;
    s32 jitter_z;
    s16 position_x;
    s16 position_y;
    s16 position_z;
    void *init_data;
    ObjectPosition *dest_x;
    ObjectPosition *dest_y;
    ObjectPosition *dest_z;

    object_cursor = allocate_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &source->next);
    if (object_cursor != NULL) {
        object_cursor->update_callback = lower_and_fade_effect_point;
        jitter_x = rand() & 0x1F;
        position_x = source->position->x.w.i;
        dest_x = object_cursor->position;
        position_x = jitter_position(position_x, jitter_x, offset_x, -0x10);
        dest_x->x.w.i = position_x;

        jitter_y = rand() & 0x1F;
        position_y = source->position->y.w.i;
        dest_y = object_cursor->position;
        position_y = jitter_position(position_y, jitter_y, offset_y, -0x10);
        dest_y->y.w.i = position_y;

        jitter_z = rand();
        init_data = draw_linked_brightness_points;
        jitter_z &= 0x1F;
        position_z = source->position->z.w.i;
        fields = NODE_BODY(object_cursor);
        dest_z = object_cursor->position;
        position_z = jitter_position(position_z, jitter_z, offset_z, 0x10);
        dest_z->z.w.i = position_z;
        fields->direction = field_34;
        fields->brightness = field_52;
        register_node(object_cursor, init_data);
        fields->color = color;
    }
}
