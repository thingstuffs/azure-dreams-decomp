#include "engine/node/allocation.h"
#include "shared/actor_status_flags.h"
#include "engine/node/registration.h"
#include "slus.h"
#include "shared/actor_property_flags.h"
#include "shared/monster_ids.h"
#include "dungeon/level.h"

struct ObjectNodeHeader;
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/position.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "dungeon/data.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/tile.h"

/* Creates a wall monster on a tile, on the player's side if spawn_kind is 1. It starts as a Wall of Ice; the caller
 * makes it a Wall of Fire. Returns its actor record, or NULL. */
ActorRecord *spawn_wall_of_fire(s16 spawn_kind, s16 tile_x, s16 tile_y, s16 height) {
    s32 tile_flags;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    ObjectNodeHeader *object;
    ActorRecord *actor;
    u8 saved_x;
    u8 saved_y;
    u8 call_x;
    u8 call_y;

    actor = NULL;
    saved_x = tile_x;
    saved_y = tile_y;
    object = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != NULL) {
        actor = NODE_BODY(object);
        actor->creature.species = MONSTER_WALL_OF_ICE;
        if (spawn_kind == WALL_SPAWN_PLAYER_SIDE) {
            actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            actor->creature.state_flags |= ACTOR_PLAYER_SIDE;
        }
        register_node(object, project_sprite_chain);
        position = object->position;
        position->z.w.i = height;
        sprite = object->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->tile_x = saved_x;
        sprite->tile_y = saved_y;
        sprite->scale_x = sprite->scale_y = ONE * 3 / 2;
        select_record_entry_and_value(sprite, wall_of_fire_sprite_entries, 0);
        object->update_callback = &update_wall_of_fire;
        actor->action_callback.handler = &update_wall_of_fire_turn;
        sprite->room_index = find_active_room_at_tile(sprite->tile_x, sprite->tile_y);
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        actor->creature.ground_height =
            sample_terrain_surface_height(position->x.w.i, position->y.w.i, position->z.w.i);
        sprite->color.word = GPU_COLOR_WORD(GPU_POLY_FT4, COLOR_NEUTRAL);
        sprite->flags |= SPRITE_OFFSCREEN;
        insert_node_before_primary_actor(object);
        call_x = sprite->tile_x;
        call_y = sprite->tile_y;
        tile_flags = TILE_OTHER_SIDE_COUNT_MASK;
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            tile_flags = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        set_tile_flags_or_count_occupant(call_x, call_y, tile_flags);
        actor->action_id = ACTOR_STATE_NO_OP;
        actor->route_room = ROUTE_ROOM_NONE;
        actor->creature.state_flags |= ACTOR_REFRESH_GROUND | ACTOR_ASLEEP;
    }
    return actor;
}
