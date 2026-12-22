#include "dungeon/monster/saber.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "records/Rec_D_80082E80.h"
#include "engine/graphics.h"
#include "dungeon/level.h"
#include "dungeon/item.h"
#include "dungeon/monster/ghosh.h"
#include "dungeon/monster/ghosh_frames.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"

extern s32 check_movement_clearance_and_height(u32, void *, void *, s16);

/* Advance the entity along its path and update its heading and movement state. */
void advance_entity_along_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 step_index;
    s32 old_tile_flags;
    s16 heading;
    s32 move_result;
    s32 raw_result;
    u8 *step;
    s32 new_tile_flags;
    s32 tile_x;
    s32 tile_y;
    s32 move_state;
    s32 next_x;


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

    old_tile_flags = actor->flags1C;
    tile_x = sprite->tile_x;
    tile_y = sprite->tile_y;
    old_tile_flags &= ACTOR_PLAYER_SIDE;
    update_map_cell_flags_with_item_limit(tile_x, tile_y, old_tile_flags ? 0x300 : 0x3000);

    heading = get_rounded_facing_and_rounding_flag(tile_x, tile_y,
                            actor->path_x[actor->action_param],
                            actor->path_y[actor->action_param],
                            &body->action_state_flags);
    raw_result = check_movement_clearance_and_height(heading, sprite, actor, 0x20);

    next_x = actor->path_x[actor->action_param];
    raw_result = raw_result << 16;
    sprite->tile_x = next_x;
    step = actor->path_y;
    step += actor->action_param;
    move_result = raw_result >> 16;
    /* BYTES: the loop that runs once keeps these statements in the original order; without it they change order. */
    do {
        sprite->tile_y = *step;
        step_index = (u16)actor->action_param;
    } while (0);
    new_tile_flags = actor->flags1C;
    step_index++;
    new_tile_flags &= ACTOR_PLAYER_SIDE;
    actor->action_param = step_index;
    cycle_map_cell_flags(sprite->tile_x, sprite->tile_y,
                  new_tile_flags ? 0x300 : 0x3000);
    actor->facing = heading;

    if (move_result == 3) {
        if (!(g_dungeon_status.flags & 0x80) && !(sprite->flags & SPRITE_OFFSCREEN)) {
            func_8016C698(body, position, sprite, actor);
        } else {
            body->action_id = ACTOR_STATE_WALK;
        }
    } else {
        body->action_id = move_state;
    }

    body->action_callback.handler = 0;
    actor->flags1C |= ACTOR_REFRESH_GROUND;
    if (g_dungeon_status.flags & 0x80) {
        body->action_timer = 0;
        return;
    }

    body->action_timer = 8;
    tile_x = actor->movement_queue_state;
    if (tile_x > 0) {
        body->action_timer = 8 / tile_x;
    }
}
