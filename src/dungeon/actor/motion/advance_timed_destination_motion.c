#include "common.h"
#include "dungeon/actor/motion.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/player.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Advances timed movement toward a destination and handles completion. */
void advance_timed_destination_motion(PlayerRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 state;
    s32 vertical_speed;
    state = action->actor.action_phase;
    switch (state) {
    case PLAYER_HOP_BEGIN:
    case PLAYER_HOP_LOW_BEGIN:
    case PLAYER_HOP_HIGH_BEGIN:
        action->actor.action_timer--;
        if (action->actor.action_timer > 0)
            return;
        state = action->actor.action_phase;
        vertical_speed = PLAYER_HOP_LOW_BEGIN;
        if (state == PLAYER_HOP_BEGIN) {
            vertical_speed = -0x100000;
        } else if (state == vertical_speed) {
            vertical_speed = -0x80000;
        } else {
            vertical_speed = -0x140000;
        }
        motion->velocity_z.v = vertical_speed;
        process_unflagged_linked_entries_alt(actor->next_actor_header);
        process_unflagged_linked_entries(actor->next_actor_header);
        g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
        action->actor.action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        action->actor.action_phase++;
        play_sound_if_enabled(0x50A);
        return;
    case PLAYER_HOP_MOVE:
    case PLAYER_HOP_LOW_MOVE:
    case PLAYER_HOP_HIGH_MOVE:
        if (g_dungeon_status.movement_frames_left != 0) {
            s32 target_x, current_x, current_y;
            target_x = tile_origin(sprite->tile_x);
            current_x = motion->x.w.i - TILE_SIZE / 2;
            motion->velocity_x.v = ((target_x - current_x) << 16) / g_dungeon_status.movement_frames_left;
            current_y = motion->y.w.i - TILE_SIZE / 2;
            motion->velocity_y.v = ((tile_origin(sprite->tile_y) - current_y) << 16) / g_dungeon_status.movement_frames_left;
        }
        g_dungeon_status.movement_frames_left--;
        if (g_dungeon_status.movement_frames_left > 0)
            return;
        g_dungeon_status.movement_frames_left = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (action->actor.action_phase >= PLAYER_HOP_HIGH_BEGIN) {
            g_dungeon_status.movement_frames_left = 1;
            action->actor.action_phase++;
            return;
        }
        if (action->trap_index >= 0) {
            begin_player_trap_trigger(action, motion, sprite, actor);
            return;
        }
        action->actor.action_callback.player_handler = update_actor_commands_and_facing;
        return;
    case PLAYER_HOP_HIGH_LAND:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            g_dungeon_status.movement_frames_left = 0;
            if (action->trap_index >= 0) {
                begin_player_trap_trigger(action, motion, sprite, actor);
                return;
            }
            action->actor.action_callback.player_handler = update_actor_commands_and_facing;
        }
        return;
    default:
        return;
    }
}
