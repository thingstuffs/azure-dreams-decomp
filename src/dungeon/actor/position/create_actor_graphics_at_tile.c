#include "shared/actor_status_flags.h"
#include "slus.h"
#include "shared/actor_property_flags.h"
#include "shared/monster_ids.h"
#include "engine/node/allocation.h"
#include "dungeon/level.h"
#include "engine/node.h"
struct Entry;

struct ObjectNodeHeader;
#include "common.h"
#include "dungeon/actor.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"

#include "slus/gp_shared_81510.h"
#include "dungeon/actor/state.h"
#include "dungeon/player/object.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"

#include "shared/sprite_source.h"
#include "dungeon/actor/position.h"
#include "dungeon/effect/transform.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/tile.h"

/* Creates a wall monster on a tile, on the player's side if the kind is 1. It starts as a Wall of Ice; the caller
 * gives it its species. Returns its actor record, or NULL. */
void *create_wall_of_storm_actor(s16 object_kind, s16 tile_x, s16 tile_y, s16 height) {
    s32 tile_flags;
    SpriteFrameState *graphics;
    ObjectPosition *position;
    ObjectNodeHeader *object;
    ActorRecord *state;
    u8 saved_x;
    u8 saved_y;
    u8 call_x;
    u8 call_y;

    state = NULL;
    saved_x = tile_x;
    saved_y = tile_y;
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != NULL) {
        state = NODE_BODY(object);
        state->creature.species = MONSTER_WALL_OF_ICE;
        if (object_kind == 1) {
            state->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            state->creature.state_flags |= ACTOR_PLAYER_SIDE;
        }
        register_node(object, &render_visible_sprite_chain);
        position = object->position;
        position->z.w.i = height;
        graphics = object->sprite;
        graphics->tile_x = saved_x;
        graphics->tile_y = saved_y;
        select_record_entry_and_value(graphics, wall_of_storm_sprite_sources, 0);
        graphics->clut = CLUT_ID(32, 504);
        graphics->scale_x = ONE * 3 / 2;
        graphics->scale_y = ONE * 2;
        graphics->flags = graphics->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        graphics->tpage_abr |= BLEND_ADD;
        graphics->flags |= SPRITE_OWN_CLUT;
        object->update_callback = &dispatch_actor_actions_and_integrate_gravity;
        state->action_callback.handler = &advance_actor_status_turn_second;
        graphics->room_index = find_active_rect_containing_point(graphics->tile_x, graphics->tile_y);
        set_record_integer_tile_center(position, graphics->tile_x, graphics->tile_y);
        state->creature.ground_height = sample_terrain_surface_height(position->x.w.i, position->y.w.i, position->z.w.i);
        graphics->color.word = COLOR_NEUTRAL;
        graphics->flags |= SPRITE_OFFSCREEN;
        insert_node_before_primary_actor(object);
        call_x = graphics->tile_x;
        call_y = graphics->tile_y;
        tile_flags = TILE_OTHER_SIDE_COUNT_MASK;
        if (state->creature.state_flags & ACTOR_PLAYER_SIDE) {
            tile_flags = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        set_tile_flags_or_count_occupant(call_x, call_y, tile_flags);
        state->action_id = ACTOR_STATE_NO_OP;
        state->route_room = -1;
        state->action_count = 0;
        state->creature.state_flags |= ACTOR_REFRESH_GROUND | ACTOR_ASLEEP;
    }
    return state;
}
