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


/* Updates the default or linked state and dispatches action (3, 6). */
void refresh_actor_proximity_state(ActorRecord *actor) {
    if ((actor == 0) || (actor->species == 0)) {
        SpriteFrameState *state = &reference_tile_object;

        state->room_index = find_active_rect_containing_point(state->tile_x, state->tile_y);
        update_all_actor_proximity_flags(3, 6);
        return;
    } else {
        SpriteFrameState *state = NODE_HEADER(actor)->sprite;

        state->room_index = find_active_rect_containing_point(state->tile_x, state->tile_y);
        update_actor_proximity_flag(state, actor, NOTICE_RANGE_TILES, FORGET_RANGE_TILES, &actor->route_room);
    }
}
