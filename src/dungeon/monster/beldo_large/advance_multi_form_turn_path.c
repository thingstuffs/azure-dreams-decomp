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
#include "dungeon/monster/beldo_large.h"
#include "dungeon/data.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/tile.h"
#include "dungeon/level/movement_limits.h"

/* Advance the actor along its path and update its animation, facing, and movement timing. */
void advance_multi_form_turn_path(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                  ActorRecord *actor) {
    s32 path_count;
    s32 tile_mask;
    s32 pose;
    s32 step_count;
    s32 old_x;
    s32 old_y;
    s16 direction;

    if ((s8)actor->creature.movement_queue_state <= 0) {
        return;
    }
    path_count = actor->creature.movement_queue_state;
    if (actor->creature.action_param >= path_count) {
        return;
    }

    pose = body->tail.scratch.beldo_large.pose;
    switch (pose) {
    case BELDO_FORM_FIRST:
        if (sprite->frameTable != beldo_initial_form_move_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, beldo_initial_form_move_direction_frames, actor->creature.facing);
        }
        break;
    case BELDO_FORM_UNUSED:
        if (sprite->frameTable != beldo_variant_form_move_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, beldo_variant_form_move_direction_frames, actor->creature.facing);
        }
        break;
    case BELDO_FORM_SECOND:
        if (sprite->frameTable != beldo_mid_form_move_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, beldo_mid_form_move_direction_frames, actor->creature.facing);
        }
        break;
    case BELDO_FORM_THIRD:
        if (sprite->frameTable != beldo_final_form_move_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, beldo_final_form_move_direction_frames, actor->creature.facing);
        }
        break;
    }

    tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
    old_x = sprite->tile_x;
    old_y = sprite->tile_y;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(old_x, old_y, tile_mask);

    direction = get_rounded_facing_and_rounding_flag(old_x, old_y, actor->creature.path_x[actor->creature.action_param],
                                                     actor->creature.path_y[actor->creature.action_param],
                                                     &body->action_state_flags);
    check_movement_clearance_and_height(direction, sprite, actor, HEIGHT_STEP);

    sprite->tile_x =
        actor->creature.path_x[actor->creature.action_param];
    sprite->tile_y =
        actor->creature.path_y[actor->creature.action_param];
    actor->creature.action_param++;

    set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y,
                                     (actor->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK
                                                                                       : TILE_OTHER_SIDE_COUNT_MASK);

    actor->creature.facing = direction;
    body->action_id = ACTOR_STATE_WALK;
    body->action_callback.handler = NULL;
    actor->creature.state_flags |= ACTOR_REFRESH_GROUND;

    if (g_dungeon_status.flags & TURN_FAST) {
        body->action_timer = 0;
        return;
    }

    if (body->tail.scratch.beldo_large.state != BELDO_STAGE_OPENING) {
        body->action_timer = 16;
    } else {
        body->action_timer = 8;
    }
    step_count = actor->creature.movement_queue_state;
    if (step_count > 0) {
        body->action_timer /= step_count;
    }
}
