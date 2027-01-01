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
#include "shared/monster_ids.h"

/* Refresh this actor's room and awareness of the player. For the player or a null argument, refresh the player's
 * room and every other actor's awareness. */
void refresh_actor_proximity_state(ActorRecord *actor) {
    if ((actor == NULL) || (actor->creature.species == MONSTER_PLAYER)) {
        SpriteFrameState *sprite = &reference_tile_object;

        sprite->room_index = find_active_room_at_tile(sprite->tile_x, sprite->tile_y);
        update_actors_player_awareness(NOTICE_RANGE_TILES, FORGET_RANGE_TILES);
        return;
    } else {
        SpriteFrameState *sprite = NODE_HEADER(actor)->sprite;

        sprite->room_index = find_active_room_at_tile(sprite->tile_x, sprite->tile_y);
        update_actor_proximity_flag(sprite, actor, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &actor->route_room);
    }
}
