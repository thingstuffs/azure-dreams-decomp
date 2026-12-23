#include "shared/actor_status_flags.h"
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

extern s16 check_movement_clearance_and_height(s16, void *, void *, s16);

/* Advance the actor along its path and update its animation, facing, and movement timing. */
void advance_multi_form_turn_path(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 path_count;
    s32 move_mode;
    s32 behavior;
    s32 step_count;
    s32 old_x;
    s32 old_y;
    s16 direction;

    if ((s8)actor->movement_queue_state <= 0) {
        return;
    }
    path_count = actor->movement_queue_state;
    if (actor->action_param >= path_count) {
        return;
    }

    behavior = body->tail.scratch.beldo_large.pose;
    switch (behavior) {
    case BELDO_FORM_FIRST:
        if (sprite->frameTable != beldo_large_frame_set_10) {
            sprite->frameTable = beldo_large_frame_set_10;
            select_sprite_entry(sprite,
                beldo_large_frame_set_10[VIEW_DIRECTION(actor->facing)],
                0);
        }
        break;
    case BELDO_FORM_UNUSED:
        if (sprite->frameTable != beldo_large_frame_set) {
            sprite->frameTable = beldo_large_frame_set;
            select_sprite_entry(sprite,
                beldo_large_frame_set[VIEW_DIRECTION(actor->facing)],
                0);
        }
        break;
    case BELDO_FORM_SECOND:
        if (sprite->frameTable != beldo_large_frame_set_15) {
            sprite->frameTable = beldo_large_frame_set_15;
            select_sprite_entry(sprite,
                beldo_large_frame_set_15[VIEW_DIRECTION(actor->facing)],
                0);
        }
        break;
    case BELDO_FORM_THIRD:
        if (sprite->frameTable != beldo_large_frame_set_16) {
            sprite->frameTable = beldo_large_frame_set_16;
            select_sprite_entry(sprite,
                beldo_large_frame_set_16[VIEW_DIRECTION(actor->facing)],
                0);
        }
        break;
    }

    move_mode = TILE_OTHER_SIDE_COUNT_MASK;
    old_x = sprite->tile_x;
    old_y = sprite->tile_y;
    if (actor->flags1C & ACTOR_PLAYER_SIDE) {
        move_mode = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(old_x, old_y, move_mode);

    direction = get_rounded_facing_and_rounding_flag(old_x, old_y,
                              actor->path_x[actor->action_param],
                              actor->path_y[actor->action_param], &body->action_state_flags);
    check_movement_clearance_and_height(direction, sprite, actor, HEIGHT_STEP);

    sprite->tile_x =
        actor->path_x[actor->action_param];
    sprite->tile_y =
        actor->path_y[actor->action_param];
    actor->action_param++;

    cycle_map_cell_flags(sprite->tile_x, sprite->tile_y,
                  (actor->flags1C & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);

    actor->facing = direction;
    body->action_id = ACTOR_STATE_WALK;
    body->action_callback.handler = 0;
    actor->flags1C |= ACTOR_REFRESH_GROUND;

    if (g_dungeon_status.flags & TURN_FAST) {
        body->action_timer = 0;
        return;
    }

    if (body->tail.scratch.beldo_large.state != 0) {
        body->action_timer = 0x10;
    } else {
        body->action_timer = 8;
    }
    step_count = actor->movement_queue_state;
    if (step_count > 0) {
        body->action_timer =
            body->action_timer / step_count;
    }
}
