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

/* Creates a dungeon object at the given tile and height, initializing its sprite and tile flags. */
void *create_wall_of_fire_actor(s16 spawn_kind, s16 tile_x, s16 tile_y, s16 height) {
    s32 tile_flags;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    ObjectNodeHeader *object;
    ActorRecord *state;
    u8 saved_x;
    u8 saved_y;
    u8 call_x;
    u8 call_y;

    state = 0;
    saved_x = tile_x;
    saved_y = tile_y;
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != 0) {
        state = NODE_BODY(object);
        state->creature.species = MONSTER_WALL_OF_ICE;
        if (spawn_kind == 1) {
            state->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            state->creature.state_flags |= ACTOR_PLAYER_SIDE;
        }
        register_node(object, project_sprite_chain);
        position = object->position;
        position->z.w.i = height;
        sprite = object->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->tile_x = saved_x;
        sprite->tile_y = saved_y;
        sprite->scale_x = sprite->scale_y = ONE * 3 / 2;
        select_record_entry_and_value(sprite, &wall_of_fire_sprite_entries, 0);
        object->update_callback = &update_wall_of_fire;
        state->action_callback.handler = &process_actor_status_transitions;
        sprite->room_index = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        state->creature.ground_height = sample_terrain_surface_height(position->x.w.i, position->y.w.i, position->z.w.i);
        sprite->color.word = GPU_COLOR_WORD(GPU_POLY_FT4, 0x808080);
        sprite->flags |= SPRITE_OFFSCREEN;
        insert_node_before_primary_actor(object);
        call_x = sprite->tile_x;
        call_y = sprite->tile_y;
        tile_flags = TILE_OTHER_SIDE_COUNT_MASK;
        if (state->creature.state_flags & ACTOR_PLAYER_SIDE) {
            tile_flags = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        set_tile_flags_or_count_occupant(call_x, call_y, tile_flags);
        state->action_id = ACTOR_STATE_NO_OP;
        state->route_room = -1;
        state->creature.state_flags |= ACTOR_REFRESH_GROUND | ACTOR_ASLEEP;
    }
    return state;
}
