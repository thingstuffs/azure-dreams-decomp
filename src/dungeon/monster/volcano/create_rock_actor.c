#include "shared/actor_status_flags.h"
#include "slus.h"
#include "shared/actor_property_flags.h"
#include "shared/monster_ids.h"
#include "engine/node/allocation.h"
#include "dungeon/level.h"
#include "engine/node.h"

struct ObjectNodeHeader;
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/position.h"
#include "dungeon/actor/callback.h"
#include "dungeon/player/object.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"

#include "dungeon/monster/action_effects.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/tile.h"

/* Creates a rock on a tile, on the player's side if player_side is 1. It starts as a Wall of Ice; the caller makes it a
 * rock. Returns its actor record, or NULL. */
ActorRecord *create_rock_actor(s16 player_side, s16 tile_x, s16 tile_y, s16 spawn_height) {
    ObjectPosition *position;
    ActorRecord *entity = NULL;
    ObjectNodeHeader *object;
    u8 saved_tile_y = tile_y;
    u8 saved_tile_x = tile_x;
    SpriteFrameState *sprite;
    s16 ground_height;
    s32 tile_flags;
    u8 sprite_tile_x;
    u8 sprite_tile_y;

    object = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != NULL) {
        entity = NODE_BODY(object);
        entity->creature.species = MONSTER_WALL_OF_ICE;
        if (player_side == 1) {
            entity->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            entity->creature.state_flags |= ACTOR_PLAYER_SIDE;
        }
        register_node(object, project_sprite_chain);
        position = object->position;
        position->z.w.i = spawn_height;
        sprite = object->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->tile_x = saved_tile_x;
        sprite->tile_y = saved_tile_y;
        sprite->clut = CLUT_ID(0, 505);
        sprite->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(sprite, volcano_rock_sprite_sources, 0);
        object->update_callback = &update_volcano_rock;
        entity->action_callback.handler = update_volcano_rock_turn;
        sprite->room_index =
            find_active_room_at_tile(sprite->tile_x, sprite->tile_y);
        set_record_integer_tile_center(position, sprite->tile_x,
                                       sprite->tile_y);
        ground_height = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                      position->z.w.i);
        entity->creature.ground_height = ground_height;
        entity->height_offset.value = 0;
        entity->height_offset.parts.high = spawn_height - ground_height;
        sprite->color.word = GPU_COLOR_WORD(GPU_POLY_FT4, 0x808080);
        sprite->flags |= SPRITE_OFFSCREEN;
        insert_node_before_primary_actor(object);
        sprite_tile_x = sprite->tile_x;
        sprite_tile_y = sprite->tile_y;
        tile_flags = TILE_OTHER_SIDE_COUNT_MASK;
        if (entity->creature.state_flags & ACTOR_PLAYER_SIDE) {
            tile_flags = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        set_tile_flags_or_count_occupant(sprite_tile_x, sprite_tile_y, tile_flags);
        entity->action_id = ACTOR_STATE_NO_OP;
        entity->route_room = ROUTE_ROOM_NONE;
        entity->creature.state_flags |= (ACTOR_REFRESH_GROUND | ACTOR_ASLEEP);
    }
    return entity;
}
