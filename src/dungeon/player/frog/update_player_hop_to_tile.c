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
#include "shared/audio_commands.h"

/* Carries out the player's hop to the next tile, then springs a trap there or gives back control. */
void update_player_hop_to_tile(PlayerRecord *action, ObjectPosition *motion, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    u8 state;
    s32 phase_or_speed;
    state = action->actor.action_phase;
    switch (state) {
    case PLAYER_HOP_BEGIN:
    case PLAYER_HOP_LOW_BEGIN:
    case PLAYER_HOP_HIGH_BEGIN:
        action->actor.action_timer--;
        if (action->actor.action_timer > 0)
            return;
        state = action->actor.action_phase;
        phase_or_speed = PLAYER_HOP_LOW_BEGIN;
        if (state == PLAYER_HOP_BEGIN) {
            phase_or_speed = -0x100000;
        } else if (state == phase_or_speed) {
            phase_or_speed = -0x80000;
        } else {
            phase_or_speed = -0x140000;
        }
        motion->velocity_z.v = phase_or_speed;
        advance_party_turn_fractions(actor->creature.next_actor_header);
        advance_non_party_turn_fractions(actor->creature.next_actor_header);
        g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
        action->actor.action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        action->actor.action_phase++;
        play_sound_if_enabled(AUDIO_JUMP);
        return;
    case PLAYER_HOP_MOVE:
    case PLAYER_HOP_LOW_MOVE:
    case PLAYER_HOP_HIGH_MOVE:
        if (g_dungeon_status.movement_frames_left != 0) {
            motion->velocity_x.v =
                (distance_to_tile_center(sprite->tile_x, motion->x.w.i) << 16) / g_dungeon_status.movement_frames_left;
            motion->velocity_y.v =
                (distance_to_tile_center(sprite->tile_y, motion->y.w.i) << 16) / g_dungeon_status.movement_frames_left;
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
