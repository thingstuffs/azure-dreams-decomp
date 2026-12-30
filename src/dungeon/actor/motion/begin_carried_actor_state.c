#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/entity.h"
#include "dungeon/actor/motion.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/map_cell_flags.h"

/* Start being carried. Remove the actor from the tile count, disable gravity and hovering, and copy the carrier's
 * facing into movement_facing. */
void begin_carried_actor_state(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    u8 tile_x;
    u8 tile_y;
    s32 update_mask;

    body->action_id = ACTOR_STATE_CARRIED;
    body->action_phase = 0;
    body->action_callback.handler = NULL;
    tile_x = sprite->tile_x;
    tile_y = sprite->tile_y;
    update_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        update_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(tile_x, tile_y, update_mask);
    body->action_state_flags |= ACTION_NO_GRAVITY;
    actor->creature.state_flags &= ~ACTOR_HOVERING;
    body->action_timer = 0;
    actor->creature.movement_facing = actor->creature.target->creature.facing;
}
