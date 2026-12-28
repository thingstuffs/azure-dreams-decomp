#include "shared/entity.h"
#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/monster/beldo_large.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "engine/node/allocation.h"
#include "engine/node.h"



#include "engine/menu.h"
#include "dungeon/level/movement_limits.h"


/* Creates an item effect sprite a little above Beldo and offset in Y, stores it in beldo_linked_item_effect_object
 * and starts its vertical motion. */
void create_beldo_item_effect(void)
{
    u16 source_z;
    ObjectPosition *source_pos;
    LinkedObjectPositionBody *object_data;
    void *source_data;
    ObjectNodeHeader *object;
    SpriteFrameState *render_flags;
    ObjectPosition *object_pos;
    SpriteFrameState *render_state;

    source_pos = beldo_actor_node->position;
    source_data = NODE_BODY(beldo_actor_node);
    object = allocate_list_node(NODE_WITH_SPRITE, &beldo_actor_node->next);
    if (object != NULL) {
        object->update_callback = update_hikewne_egg_and_place_on_landing;
        object_data = NODE_BODY(object);
        register_node(object, project_sprite_chain);
        render_flags = object->sprite;
        render_flags->flags =
            (render_flags->flags & (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS)));
        object_data->owner = source_data;
        object_pos = object->position;
        object_pos->x.w.i = source_pos->x.w.i;
        object_pos->y.w.i = source_pos->y.w.i;
        object_pos->z.w.i =
            source_pos->z.w.i;
        source_z = source_pos->z.w.i;
        object_pos->y.w.i -= 0x140;
        object_pos->velocity_z.w.i = source_z; object_pos->z.w.i -= 0x20;
        render_state = object->sprite;
        render_state->scale_x = render_state->scale_y = ONE;
        render_state->depth_bias = 6;
        object_data->tile_x =
            (source_pos->x.w.i - TILE_SIZE / 2) / TILE_SIZE;
        object_data->tile_y =
            (source_pos->y.w.i - TILE_SIZE / 2) / TILE_SIZE;
        render_state->color.c.r = render_state->color.c.g = render_state->color.c.b = COLOR_NEUTRAL_LEVEL;
        render_state->source = item_effect_descriptor;
        beldo_linked_item_effect_object = object;
    }
}
