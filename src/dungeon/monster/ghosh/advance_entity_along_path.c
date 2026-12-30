#include "dungeon/monster/saber.h"
#include "shared/dungeon_height_query.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "engine/graphics.h"
#include "dungeon/level.h"
#include "dungeon/item.h"
#include "dungeon/monster/ghosh.h"
#include "dungeon/monster/ghosh_frames.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/tile.h"
#include "dungeon/level/movement_limits.h"

/* Advance the entity along its path and update its heading and movement state. */
void advance_entity_along_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    s16 heading;
    s32 x_result_or_steps;
    s32 y;

    if ((s8)actor->creature.movement_queue_state <= 0) {
        return;
    }

    if (body->action_id != ACTOR_STATE_WALK) {
        body->height_offset.value = 0;
        position->velocity_z.v = 0;
        body->fall_ticks = 0;
    }

    if (actor->creature.movement_queue_state <= actor->creature.action_param) {
        return;
    }

    if (sprite->frameTable != ghosh_move_direction_frames) {
        SELECT_VIEW_FRAMES(sprite, ghosh_move_direction_frames, actor->creature.facing);
    }

    x_result_or_steps = sprite->tile_x;
    y = sprite->tile_y;
    update_map_cell_flags_with_item_limit(
        x_result_or_steps, y,
        (actor->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
    heading = get_rounded_facing_and_rounding_flag(x_result_or_steps, y,
                                                   actor->creature.path_x[actor->creature.action_param],
                                                   actor->creature.path_y[actor->creature.action_param],
                                                   &body->action_state_flags);
    x_result_or_steps = check_movement_clearance_and_height(heading, sprite, actor, HEIGHT_STEP);
    sprite->tile_x = actor->creature.path_x[actor->creature.action_param];
    sprite->tile_y = actor->creature.path_y[actor->creature.action_param];
    actor->creature.action_param++;
    set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y,
                                     (actor->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK
                                                                                       : TILE_OTHER_SIDE_COUNT_MASK);
    actor->creature.facing = heading;

    if (x_result_or_steps == MOVE_UP) {
        if (!(g_dungeon_status.flags & TURN_FAST) && !(sprite->flags & SPRITE_OFFSCREEN)) {
            begin_monster_hop_to_tile_from_ground(body, position, sprite, actor);
        } else {
            body->action_id = ACTOR_STATE_WALK;
        }
    } else {
        body->action_id = ACTOR_STATE_WALK;
    }

    body->action_callback.handler = NULL;
    actor->creature.state_flags |= ACTOR_REFRESH_GROUND;
    if (g_dungeon_status.flags & TURN_FAST) {
        body->action_timer = 0;
        return;
    }

    body->action_timer = 8;
    x_result_or_steps = actor->creature.movement_queue_state;
    if (x_result_or_steps > 0) {
        body->action_timer = 8 / x_result_or_steps;
    }
}
