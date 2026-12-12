#include "shared/entity.h"
#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/monster/beldo_large.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "engine/node/allocation.h"
#include "engine/node.h"

#ifndef NULL
#define NULL 0
#endif


extern s32 item_effect_descriptor;


/* Creates a linked object and initializes its position and rendering state. */
void create_linked_object_position(void)
{
    s32 object_z;
    u16 source_z;
    u16 object_y;
    ObjectPosition *source_pos;
    LinkedObjectPositionBody *object_data;
    void *source_data;
    ObjectNodeHeader *object;
    SpriteFrameState *render_flags;
    ObjectPosition *object_pos;
    SpriteFrameState *render_state;

    source_pos = beldo_actor_nodes->position;
    source_data = NODE_BODY(beldo_actor_nodes);
    object = allocate_list_node(0x12, &beldo_actor_nodes->next);
    if (object != NULL) {
        object->update_callback = update_vertical_motion_and_effect;
        object_data = NODE_BODY(object);
        register_node(object, project_sprite_chain);
        render_flags = object->sprite;
        render_flags->flags =
            (u16)(render_flags->flags & 0xFFF3);
        object_data->source_data = source_data;
        object_pos = object->position;
        object_pos->x.w.i = (u16)source_pos->x.w.i;
        object_pos->y.w.i = (u16)source_pos->y.w.i;
        object_pos->z.w.i =
            source_pos->z.w.i;
        source_z = source_pos->z.w.i;
        object_y = object_pos->y.w.i;
        object_z = (u16)object_pos->z.w.i;
        object_pos->y.w.i = (u16)(object_y - 0x140);
        object_pos->velocity_z.w.i = source_z;
        object_pos->z.w.i = (u16)(object_z - 0x20);
        render_state = object->sprite;
        render_state->scale_y = 0x1000;
        render_state->scale_x = 0x1000;
        render_state->depth_bias = 6;
        object_data->tile_x =
            (source_pos->x.w.i - 0x20) / 0x40;
        object_data->tile_y =
            (source_pos->y.w.i - 0x20) / 0x40;
        render_state->color.c.b = 0x80;
        render_state->color.c.g = 0x80;
        render_state->color.c.r = 0x80;
        render_state->source = &item_effect_descriptor;
        beldo_linked_item_effect_object = object;
    }
}
