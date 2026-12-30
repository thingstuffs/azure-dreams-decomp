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

#include "shared/sprite_forward_declarations.h"
#include "dungeon/actor/state.h"
#include "dungeon/player/object.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"

#include "shared/sprite_source.h"
#include "dungeon/actor/position.h"
#include "dungeon/spell/deorock/storm_wall_sprites.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/tile.h"
#include "dungeon/effect.h"

/* Creates a wall monster on a tile, on the player's side if the kind is 1. It starts as a Wall of Ice; the caller
 * gives it its species. Returns its actor record, or NULL. */
void *create_wall_of_storm_actor(s16 spawn_kind, s16 tile_x, s16 tile_y, s16 height) {
    s32 tile_flags;
    SpriteFrameState *graphics;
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
    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != NULL) {
        actor = NODE_BODY(object);
        actor->creature.species = MONSTER_WALL_OF_ICE;
        if (spawn_kind == WALL_SPAWN_PLAYER_SIDE) {
            actor->creature.property_flags |= ACTOR_BASE_PLAYER_SIDE;
            actor->creature.state_flags |= ACTOR_PLAYER_SIDE;
        }
        register_node(object, &render_visible_sprite_chain);
        position = object->position;
        position->z.w.i = height;
        graphics = object->sprite;
        graphics->tile_x = saved_x;
        graphics->tile_y = saved_y;
        select_record_entry_and_value(graphics, wall_of_storm_sprite_sources, 0);
        graphics->clut = CLUT_ID(32, EFFECT_PALETTE_ROW_Y);
        graphics->scale_x = ONE * 3 / 2;
        graphics->scale_y = ONE * 2;
        graphics->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        graphics->tpage_abr |= BLEND_ADD;
        graphics->flags |= SPRITE_OWN_CLUT;
        object->update_callback = &dispatch_actor_actions_and_integrate_gravity;
        actor->action_callback.handler = &advance_actor_status_turn_second;
        graphics->room_index = find_active_room_at_tile(graphics->tile_x, graphics->tile_y);
        set_record_integer_tile_center(position, graphics->tile_x, graphics->tile_y);
        actor->creature.ground_height = sample_terrain_surface_height(position->x.w.i, position->y.w.i, position->z.w.i);
        graphics->color.word = COLOR_NEUTRAL;
        graphics->flags |= SPRITE_OFFSCREEN;
        insert_node_before_primary_actor(object);
        call_x = graphics->tile_x;
        call_y = graphics->tile_y;
        tile_flags = TILE_OTHER_SIDE_COUNT_MASK;
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            tile_flags = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        set_tile_flags_or_count_occupant(call_x, call_y, tile_flags);
        actor->action_id = ACTOR_STATE_NO_OP;
        actor->route_room = ROUTE_ROOM_NONE;
        actor->action_count = 0;
        actor->creature.state_flags |= ACTOR_REFRESH_GROUND | ACTOR_ASLEEP;
    }
    return actor;
}
