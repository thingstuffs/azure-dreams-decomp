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

/* Move the position one step in the actor's direction and update movement state. */
void begin_pushed_actor_move(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 next_x;
    s32 direction_index;
    s32 move_mask;

    body->action_id = ACTOR_STATE_PUSHED;
    body->action_phase = 0;
    body->action_callback.handler = 0;
    move_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->flags1C & ACTOR_PLAYER_SIDE) {
        move_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y, move_mask);
    direction_index = (actor->movement_facing >> 8) & 0xE;
    next_x = sprite->tile_x + (u8)dir_step_x[direction_index >> 1];
    next_x = (u8) next_x;
    sprite->tile_x = next_x;
    sprite->tile_y = sprite->tile_y + dir_step_y[direction_index >> 1];
    cycle_map_cell_flags(sprite->tile_x, sprite->tile_y, move_mask);
    actor->flags1C &= ~ACTOR_PUSH_PENDING;
    body->action_timer = 0x21;
    body->action_state_flags |= ACTION_NO_GRAVITY;
    g_dungeon_status.activity_counts.parts.pending_action_count++;
}
