#include "dungeon/actor/state.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "dungeon/item/state.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/item.h"
#include "dungeon/actor/awareness.h"


/* Finds the actor's room again and updates whether it notices the player; for the player, or without an actor, finds
 * the player's room and updates the notice of all actors. */
void refresh_actor_proximity_state(ActorRecord *actor) {
    if ((actor == 0) || (actor->creature.species == 0)) {
        SpriteFrameState *sprite = &reference_tile_object;

        sprite->room_index = find_active_room_at_tile(sprite->tile_x, sprite->tile_y);
        update_actors_player_awareness(3, 6);
        return;
    } else {
        SpriteFrameState *sprite = NODE_HEADER(actor)->sprite;

        sprite->room_index = find_active_room_at_tile(sprite->tile_x, sprite->tile_y);
        update_actor_proximity_flag(sprite, actor, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &actor->route_room);
    }
}
