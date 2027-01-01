#include "shared/actor_status_flags.h"
#include "shared/dungeon_height_query.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/graphics.h"
#include "dungeon/level.h"
#include "dungeon/item.h"
#include "dungeon/monster/baloon.h"
#include "dungeon/monster/baloon_frames.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/tile.h"
#include "dungeon/level/movement_limits.h"

/* Advance the actor along its queued path and update movement timing. */
void advance_baloon_along_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    s32 tile_mask;
    s16 heading;
    s32 result;

    if (((s8)actor->creature.movement_queue_state > 0) &&
        (actor->creature.movement_queue_state > actor->creature.action_param)) {
        s32 start_x;
        s32 start_y;
        s32 next_x;
        s32 next_y;

        if (sprite->frameTable != baloon_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, baloon_direction_frames, actor->creature.facing);
            body->action_count = 0;
        }

        start_x = sprite->tile_x;
        start_y = sprite->tile_y;
        tile_mask = (actor->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK
                                                                      : TILE_OTHER_SIDE_COUNT_MASK;
        update_map_cell_flags_with_item_limit(start_x, start_y, tile_mask);

        heading = get_rounded_facing_and_rounding_flag(
            start_x,
            start_y,
            actor->creature.path_x[actor->creature.action_param],
            actor->creature.path_y[actor->creature.action_param],
            &body->action_state_flags);
        result = check_movement_clearance_and_height(heading, sprite, actor, HEIGHT_STEP);

        sprite->tile_x =
            actor->creature.path_x[actor->creature.action_param];
        tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
        sprite->tile_y =
            actor->creature.path_y[actor->creature.action_param];
        actor->creature.action_param++;

        next_x = sprite->tile_x;
        next_y = sprite->tile_y;

        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        set_tile_flags_or_count_occupant(next_x, next_y, tile_mask);

        actor->creature.facing = heading;
        if (result == MOVE_UP && !(g_dungeon_status.flags & TURN_FAST) && !(sprite->flags & SPRITE_OFFSCREEN)) {
            begin_baloon_hop_to_tile(body, position, sprite, actor);
            body->action_callback.handler = NULL;
        } else {
            body->action_id = ACTOR_STATE_WALK;
            body->action_callback.handler = NULL;
        }

        actor->creature.state_flags |= ACTOR_REFRESH_GROUND;
        if (g_dungeon_status.flags & TURN_FAST) {
            body->action_timer = 0;
            return;
        }

        body->action_timer = 8;
        result = actor->creature.movement_queue_state;
        if (result > 0) {
            body->action_timer = 8 / result;
        }
    }
}
