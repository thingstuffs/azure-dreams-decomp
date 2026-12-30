#include "shared/dungeon_status.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/actor/motion.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/level.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/tile.h"

/* Start a push: move the pushed actor's place on the map one tile along its movement_facing and set it to the pushed
 * state. */
void begin_pushed_actor_move(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    s32 direction_index;
    s32 move_mask;

    body->action_id = ACTOR_STATE_PUSHED;
    body->action_phase = 0;
    body->action_callback.handler = NULL;
    move_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        move_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y, move_mask);
    direction_index = FACING_DIRECTION(actor->creature.movement_facing);
    sprite->tile_x += dir_step_x[direction_index];
    sprite->tile_y += dir_step_y[direction_index];
    set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y, move_mask);
    actor->creature.state_flags &= ~ACTOR_PUSH_PENDING;
    body->action_timer = 33;
    body->action_state_flags |= ACTION_NO_GRAVITY;
    g_dungeon_status.activity_counts.parts.pending_action_count++;
}
