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
    LinkedObjectPositionBody *body;
    ActorRecord *source_actor;
    ObjectNodeHeader *object;
    SpriteFrameState *sprite_alias;
    ObjectPosition *object_pos;
    SpriteFrameState *sprite;

    source_pos = beldo_actor_node->position;
    source_actor = NODE_BODY(beldo_actor_node);
    object = allocate_list_node(NODE_WITH_SPRITE, &beldo_actor_node->next);
    if (object != NULL) {
        object->update_callback = update_hikewne_egg_and_place_on_landing;
        body = NODE_BODY(object);
        register_node(object, project_sprite_chain);
        sprite_alias = object->sprite;
        sprite_alias->flags =
            (sprite_alias->flags & (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS)));
        body->owner = source_actor;
        object_pos = object->position;
        object_pos->x.w.i = source_pos->x.w.i;
        object_pos->y.w.i = source_pos->y.w.i;
        object_pos->z.w.i =
            source_pos->z.w.i;
        source_z = source_pos->z.w.i;
        object_pos->y.w.i -= 0x140;
        object_pos->velocity_z.w.i = source_z; object_pos->z.w.i -= 0x20;
        sprite = object->sprite;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->depth_bias = 6;
        body->tile_x =
            (source_pos->x.w.i - TILE_SIZE / 2) / TILE_SIZE;
        body->tile_y =
            (source_pos->y.w.i - TILE_SIZE / 2) / TILE_SIZE;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->source = item_effect_descriptor;
        beldo_linked_item_effect_object = object;
    }
}
