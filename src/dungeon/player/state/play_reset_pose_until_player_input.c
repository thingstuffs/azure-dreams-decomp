#include "shared/dungeon_actor_callbacks.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/tile_object.h"
#include "shared/dungeon_status.h"
#include "dungeon/player.h"
#include "dungeon/player/action_handlers_data.h"
#include "engine/graphics.h"

#include "dungeon/player/input.h"
#include "dungeon/menu/familiar_formation_menu.h"
#include "dungeon/actor/state_ids.h"

/* Holds the player's idle pose until a button is pressed, then plays the exit frames. Action input can start the
 * next action before those frames finish. */
void play_reset_pose_until_player_input(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *animation,
                                        ActorRecord *actor) {
    GameWork *game_work = &g_game_work;
    ActorRecord *actor_state = &player->actor;

    switch (actor_state->action_phase) {
    case IDLE_POSE_WAIT_FRAMES:
        if (animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            animation->frameTable = player_idle_direction_frames;
            set_sprite_animation_frame(animation,
                                       player_idle_direction_frames[NEAREST_DIRECTION(
                                           game_work->view.camera_rotation.parts.viewAngle + actor->creature.facing)],
                                       0, PLAYER_SPRITE_SLOT);
            actor_state->action_phase += 1;
        }
        break;
    case IDLE_POSE_HOLD:
        if ((u16)game_work->controller.held != 0) {
            animation->frameTable = player_idle_end_direction_frames;
            set_sprite_animation_frame(animation,
                                       player_idle_end_direction_frames[NEAREST_DIRECTION(
                                           game_work->view.camera_rotation.parts.viewAngle + actor->creature.facing)],
                                       0, PLAYER_SPRITE_SLOT);
            actor_state->action_phase += 1;

            g_dungeon_status.flags &= 0xFEFF;
            if (has_action_input_without_modifier() != 0) {
                if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
                    g_dungeon_status.flags |= TURN_INPUT_HELD;
                }
                handle_player_input(player, motion, animation, actor);
                if (actor_state->action_id != PLAYER_STATE_IDLE_POSE) {
                    player_action_handlers[actor_state->action_id](&player->actor, motion, animation, actor);
                }
            }
        }
        break;
    case IDLE_POSE_LEAVE:
        if (has_action_input_without_modifier() != 0) {
            if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
                g_dungeon_status.flags |= TURN_INPUT_HELD;
            }
            handle_player_input(player, motion, animation, actor);
            if (actor_state->action_id != PLAYER_STATE_IDLE_POSE) {
                player_action_handlers[actor_state->action_id](&player->actor, motion, animation, actor);
                return;
            }
        }

        if (animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            player->actor.action_id = ACTOR_STATE_NO_OP;
            player->actor.action_data.halves.low = 0;
            player->actor.action_callback.player_handler = handle_player_input;
        }
        break;
    }
}
