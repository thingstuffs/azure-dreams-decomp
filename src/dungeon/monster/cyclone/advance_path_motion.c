#include "shared/entity.h"
#include "shared/dungeon_height_query.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "engine/graphics.h"
#include "dungeon/level.h"
#include "dungeon/monster/cyclone.h"
#include "dungeon/monster/cyclone_frames.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/item/position.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/tile.h"
#include "dungeon/level/movement_limits.h"

/* Advance the entity along its stored path and update its heading and movement timing. */
void advance_path_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 old_cell_mask;
    s32 new_cell_mask;
    s32 heading;
    s32 step_count;
    s32 old_x;
    s32 old_y;
    s32 next_x;
    s32 next_y;
    s32 player_side;

    if (((s8)actor->creature.movement_queue_state > 0) && (actor->creature.movement_queue_state >
                                                           actor->creature.action_param)) {
        if (sprite->frameTable != cyclone_move_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, cyclone_move_direction_frames, actor->creature.facing);
        }
        old_x = sprite->tile_x;
        old_y = sprite->tile_y;
        old_cell_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            old_cell_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(old_x, old_y, old_cell_mask);
        heading = get_rounded_facing_and_rounding_flag(
            old_x, old_y, actor->creature.path_x[actor->creature.action_param],
            actor->creature.path_y[actor->creature.action_param], &body->action_state_flags);
        check_movement_clearance_and_height(heading, sprite, actor, HEIGHT_STEP);
        sprite->tile_x = actor->creature.path_x[actor->creature.action_param];
        sprite->tile_y = actor->creature.path_y[actor->creature.action_param];
        actor->creature.action_param++;
        player_side = actor->creature.state_flags & ACTOR_PLAYER_SIDE;
        next_x = sprite->tile_x;
        next_y = sprite->tile_y;
        new_cell_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (player_side) {
            new_cell_mask = TILE_PLAYER_SIDE_COUNT_MASK;
            set_tile_flags_or_count_occupant(next_x, next_y, new_cell_mask);
        } else {
            set_tile_flags_or_count_occupant(next_x, next_y, new_cell_mask);
        }
        actor->creature.facing = heading;
        body->action_id = ACTOR_STATE_WALK;
        body->action_callback.handler = NULL;
        actor->creature.state_flags |= ACTOR_REFRESH_GROUND;
        if (g_dungeon_status.flags & TURN_FAST) {
            body->action_timer = 0;
            return;
        }
        body->action_timer = 8;
        step_count = actor->creature.movement_queue_state;
        if (step_count > 0) {
            body->action_timer = 8 / step_count;
        }
    }
}
