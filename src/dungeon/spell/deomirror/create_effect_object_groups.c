#include "shared/object_node.h"
#include "dungeon/effect.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/effect/screen.h"
#include "engine/scene.h"
#include "dungeon/effect/shade.h"
#include "dungeon/effect/shade/staged_fade_data.h"
#include "engine/node.h"
#include "dungeon/effect/shade_callbacks_api.h"

#define GLOW_NODE_COUNT 0x30

/* Creates three groups of sixteen objects at the supplied coordinates. */
ObjectNodeHeader *create_effect_object_groups(s16 x, s16 y, s16 z) {
    s32 group_index;
    s32 object_index;
    s32 object_flags;
    s32 init_value = 0;
    u16 group_scale;
    ObjectNodeHeader *object;
    ObjectPosition *coords;
    SpriteFrameState *render;
    EffectObjectGroupsBody *body;
    void (*callback)(EffectObjectGroupsBody *, ObjectPosition *, SpriteFrameState *);
    void *texture;

    if (has_enough_available_nodes(GLOW_NODE_COUNT) == 0) {
        return NULL;
    }
    group_index = 2;

    callback = update_spinning_radial_group;
    texture = glow_texture_sprite_commands;

    while (group_index >= 0) {
        for (object_index = 15; object_index >= 0; object_index--) {
            object_flags = NODE_SPRITE;
            if (object_index != 0) {
                object_flags = NODE_SPRITE | NODE_EVICTABLE;
            }
            object = alloc_flagged_object_node(object_flags);
            if (object != NULL) {
                object->update_callback = callback;
                register_node(object, draw_linked_segment_aligned_quads);
                coords = object->position;
                coords->velocity_x.w.i = x;
                coords->x.w.i = x;
                coords->velocity_y.w.i = y;
                coords->y.w.i = y;
                coords->velocity_z.w.i = z;
                coords->z.w.i = z;
                render = object->sprite;
                render->depth_bias = 16;
                if (group_index != 0) {
                    render->scale_y = 0x100;
                } else {
                    render->scale_y = ONE / 2;
                }
                group_scale = render->scale_y;
                render->flags = SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                render->tpage_abr = BLEND_ADD;
                body = NODE_BODY(object);
                init_value = 8;
                render->source = texture;
                render->scale_x = group_scale;
                body->stage_ticks = init_value;
                body->max_radius = init_value;
                body->object_index = object_index;
                body->group_index = group_index;
                body->center_x = x;
                body->center_y = y;
                body->center_z = z;
            }
        }
        group_index--;
    }
    return object;
}
