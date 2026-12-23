#include "dungeon/monster/saber.h"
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

extern s16 check_movement_clearance_and_height(s16, void *, void *, s16);

/* Advance the entity along its path and update its heading and movement state. */
void advance_entity_along_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 heading;
    s32 x;
    s32 y;
    s32 move_state;


    if ((s8)actor->movement_queue_state <= 0) {
        return;
    }

    move_state = ACTOR_STATE_WALK;
    if (body->action_id != move_state) {
        body->height_offset.value = 0;
        position->velocity_z.v = 0;
        body->fall_ticks = 0;
    }

    if (actor->movement_queue_state <= actor->action_param) {
        return;
    }

    if (sprite->frameTable != ghosh_frame_set_7) {
        sprite->frameTable = ghosh_frame_set_7;
        select_sprite_entry(
            sprite,
            ghosh_frame_set_7[VIEW_DIRECTION(actor->facing)],
            0);
    }

    x = sprite->tile_x;
    y = sprite->tile_y;
    update_map_cell_flags_with_item_limit(x, y,
                  (actor->flags1C & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
    heading = get_rounded_facing_and_rounding_flag(x, y,
                            actor->path_x[actor->action_param],
                            actor->path_y[actor->action_param],
                            &body->action_state_flags);
    x = check_movement_clearance_and_height(heading, sprite, actor, HEIGHT_STEP);
    sprite->tile_x = actor->path_x[actor->action_param];
    sprite->tile_y = actor->path_y[actor->action_param];
    actor->action_param++;
    cycle_map_cell_flags(sprite->tile_x, sprite->tile_y,
                  (actor->flags1C & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
    actor->facing = heading;

    if (x == MOVE_UP) {
        if (!(g_dungeon_status.flags & TURN_FAST) && !(sprite->flags & SPRITE_OFFSCREEN)) {
            func_8016C698(body, position, sprite, actor);
        } else {
            body->action_id = ACTOR_STATE_WALK;
        }
    } else {
        body->action_id = move_state;
    }

    body->action_callback.handler = 0;
    actor->flags1C |= ACTOR_REFRESH_GROUND;
    if (g_dungeon_status.flags & TURN_FAST) {
        body->action_timer = 0;
        return;
    }

    body->action_timer = 8;
    x = actor->movement_queue_state;
    if (x > 0) {
        body->action_timer = 8 / x;
    }
}
