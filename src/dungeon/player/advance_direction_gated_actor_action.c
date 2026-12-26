#include "engine/scene.h"
#include "shared/dungeon_actor_callbacks.h"
#include "shared/game_state.h"
#include "shared/entity.h"
#include "common.h"
#include "dungeon/player/item.h"
#include "shared/sys_flags.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "engine/graphics.h"
#include "dungeon/player.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/data.h"
#include "shared/action_log_codes.h"
#include "dungeon/player/action_handlers_data.h"
#include "shared/direction.h"

/* Advance the actor's directional animation state and delayed transition. */
void advance_direction_gated_actor_action(PlayerRecord *controller, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    SVECTOR query_result;
    s32 direction;

    switch (controller->actor.action_phase) {
    case DIRECTED_POSE_TURN:
        if (VIEW_DIRECTION(actor->facing) == VIEW_DIRECTION_FRONT) {
            u8 *animation_table;

            animation_table = controller->action_frames;
            sprite->frameTable = animation_table;
            direction = VIEW_DIRECTION(actor->facing);
            set_sprite_animation_frame(sprite, animation_table[direction], controller->action_frame_index, 1);
            controller->actor.action_phase++;
        } else {
            actor->facing += ANGLE_STEP;
        }
        break;
    case DIRECTED_POSE_POSE:
        if (GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE) {
            if (sprite->flags & SPRITE_ANIM_DONE) {
                if (sprite->frameTable == player_facing_camera_direction_frames) {
                    controller->actor.action_phase = DIRECTED_POSE_HOLD_POSE;
                } else {
                    controller->actor.action_callback.player_handler = handle_player_input;
                }
            }
        } else if ((resolve_record_orientation_or_fallback(sprite->source, sprite, &query_result, 0) != 0) || (sprite->flags & SPRITE_OFFSCREEN)) {
            create_radial_effect_controller(controller->upgrade_effect_color);
            controller->actor.action_phase++;
        }
        break;
    case DIRECTED_POSE_WAIT_ACTIONS:
        if ((sprite->flags & SPRITE_OFFSCREEN) || ((s16)g_dungeon_status.activity_counts.parts.pending_action_count < 2)) {
            if (controller->pending_item_action != 0) {
                begin_deferred_player_item_effect(controller, position, sprite, actor);
                return;
            }
            sprite->frameTable = player_facing_camera_end_direction_frames;
            set_sprite_animation_frame(sprite, player_facing_camera_end_direction_frames[VIEW_DIRECTION(actor->facing)], 2, 1);
            controller->actor.action_callback.player_handler = handle_player_input;
        }
        break;
    case DIRECTED_POSE_HOLD_POSE:
    {
        controller->actor.action_timer--;
        if (controller->actor.action_timer <= 0) {
            begin_parameterized_actor_action(controller, position, sprite, player_facing_camera_end_direction_frames, 0);
        }
        break;
    }
    }
}
