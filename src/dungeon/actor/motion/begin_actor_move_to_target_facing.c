#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/entity.h"
#include "dungeon/actor/motion.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/map_cell_flags.h"

/* Reset action state, update the tile, and refresh entity flags and data. */
void begin_actor_move_to_target_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 tile_x;
    u8 tile_y;
    s32 update_mask;

    body->action_id = ACTOR_STATE_CARRIED;
    body->action_phase = 0;
    body->action_callback.handler = 0;
    tile_x = sprite->tile_x;
    tile_y = sprite->tile_y;
    update_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->flags1C & ACTOR_PLAYER_SIDE) {
        update_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(tile_x, tile_y, update_mask);
    body->action_state_flags |= ACTION_NO_GRAVITY;
    actor->flags1C &= ~ACTOR_HOVERING;
    body->action_timer = 0;
    actor->movement_facing = actor->target->facing;
}
