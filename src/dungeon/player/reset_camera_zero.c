#include "shared/dungeon_actor_callbacks.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/tile_object.h"
#include "shared/dungeon_status.h"
#include "dungeon/player.h"
#include "dungeon/player/action_handlers_data.h"
#include "engine/graphics.h"

#include "dungeon/player/input.h"
#include "dungeon/menu/select.h"

/* Advances the camera reset animation and resumes actor state handling. */
void play_reset_pose_until_player_input(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *animation, ActorRecord *transform)
{
    GameWork *camera = &g_game_work;
    ActorRecord *camera_actor = transform;
    ActorRecord *actor_state = actor;
    SpriteFrameState *sprite = animation;
    s32 phase;

    phase = actor_state->action_phase;
    switch (phase) {
    case 0:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            animation->frameTable = player_camera_reset_frames;
            set_sprite_animation_frame(animation,
                player_camera_reset_frames[((camera->view.camera_rotation.parts.viewAngle +
                    camera_actor->facing + 0x100) >> 9) & 7], 0, 1);
            actor_state->action_phase += 1;
        }
        break;
    case 1:
        if ((u16)camera->buttons != 0) {
            animation->frameTable = player_camera_reset_exit_direction_frames;
            set_sprite_animation_frame(animation,
                player_camera_reset_exit_direction_frames[((camera->view.camera_rotation.parts.viewAngle +
                    camera_actor->facing + 0x100) >> 9) & 7], 0, 1);
            actor_state->action_phase += 1;

            g_dungeon_status.flags &= 0xFEFF;
            if ((s16)has_action_input_without_modifier() != 0) {
                if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
                    g_dungeon_status.flags |= 4;
                }
                handle_player_input(actor, motion, animation, transform);
                if (actor_state->action_id != 0x17) {
                    player_action_handlers[actor_state->action_id](actor, motion, animation, transform);
                }
            }
        }
        break;
    case 2:
        if ((s16)has_action_input_without_modifier() != 0) {
            if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
                g_dungeon_status.flags |= 4;
            }
            handle_player_input(actor, motion, animation, transform);
            if (actor_state->action_id != 0x17) {
                player_action_handlers[actor_state->action_id](actor, motion, animation, transform);
                return;
            }
        }

        if (animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            actor->action_id = 0xE;
            actor->unk_A4.halves.low = 0;
            actor->unk_8C.handler = handle_player_input;
        }
        break;
    }
}
