#include "shared/entity.h"
#include "dungeon/spell/ladown/spawn_jittered_child_effect.h"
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
    s16 direction,
    s32 point_color,
    s16 brightness,
    s16 offset_x,
    s16 offset_y,
    s16 offset_z) {
    u32 color = point_color;
    ObjectNodeHeader *spawned;
    PointRecord *point;
    s32 jitter_x;
    s32 jitter_y;
    s32 jitter_z;
    s16 position_x;
    s16 position_y;
    s16 position_z;
    s32 (*draw_callback)(struct PointRecord *, struct ObjectPosition *, struct SpriteFrameState *);
    ObjectPosition *dest_x;
    ObjectPosition *dest_y;
    ObjectPosition *dest_z;

    spawned = alloc_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &source->next);
    if (spawned != NULL) {
        spawned->update_callback = lower_and_fade_effect_point;
        jitter_x = rand() & 0x1F;
        position_x = source->position->x.w.i;
        dest_x = spawned->position;
        position_x = jitter_position(position_x, jitter_x, offset_x, -0x10);
        dest_x->x.w.i = position_x;

        jitter_y = rand() & 0x1F;
        position_y = source->position->y.w.i;
        dest_y = spawned->position;
        position_y = jitter_position(position_y, jitter_y, offset_y, -0x10);
        dest_y->y.w.i = position_y;

        jitter_z = rand();
        draw_callback = draw_linked_brightness_points;
        jitter_z &= 0x1F;
        position_z = source->position->z.w.i;
        point = NODE_BODY(spawned);
        dest_z = spawned->position;
        position_z = jitter_position(position_z, jitter_z, offset_z, 0x10);
        dest_z->z.w.i = position_z;
        point->direction = direction;
        point->brightness = brightness;
        register_node(spawned, draw_callback);
        point->color = color;
    }
}
