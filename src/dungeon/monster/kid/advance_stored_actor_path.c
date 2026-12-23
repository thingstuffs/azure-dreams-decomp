#include "shared/entity.h"
#include "common.h"
#include "dungeon/monster/kid.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/actor_status.h"
#include "engine/graphics.h"
#include "dungeon/level.h"
#include "dungeon/item.h"
#include "dungeon/monster/kid_frames.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/tile.h"


   /* The movement queue index selects the next stored X and Y path entries. */

/* Advance the actor along its stored path and update movement direction and timing. */
void advance_stored_actor_path(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor)
{
    s32 step_count;
    u8 *direction_table;
    s32 old_x;
    s32 old_y;
    s32 new_x;
    s32 new_y;
    s32 tile_mask;

    if ((s8)actor->movement_queue_state <= 0) {
        return;
    }
    if (actor->movement_queue_state <= actor->action_param) {
        return;
    }

    direction_table = sprite->frameTable;
    if (direction_table != kid_direction_frames && direction_table != kid_alt_direction_frames) {
        sprite->frameTable = kid_direction_frames;
        select_sprite_entry(
            sprite,
            kid_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
        body->tail.scratch.kid.bob_frame = 0;
    }

    old_x = sprite->tile_x;
    old_y = sprite->tile_y;
    tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->flags1C & ACTOR_PLAYER_SIDE) {
        tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(old_x, old_y, tile_mask);

    sprite->tile_x =
        actor->path_x[actor->action_param];
    sprite->tile_y =
        actor->path_y[actor->action_param];
    actor->action_param++;

    new_x = sprite->tile_x;
    new_y = sprite->tile_y;
    tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->flags1C & ACTOR_PLAYER_SIDE) {
        tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    cycle_map_cell_flags(new_x, new_y, tile_mask);

    actor->facing = get_rounded_facing_and_rounding_flag(
        old_x, old_y, sprite->tile_x, sprite->tile_y,
        &body->action_state_flags);
    actor->flags1C |= ACTOR_REFRESH_GROUND;
    body->action_id = ACTOR_STATE_WALK;
    body->action_callback.handler = 0;

    if (g_dungeon_status.flags & TURN_FAST) {
        body->action_timer = 0;
        return;
    }

    body->action_timer = 8;
    step_count = actor->movement_queue_state;
    if (step_count > 0) {
        body->action_timer = 8 / step_count;
    }
}
