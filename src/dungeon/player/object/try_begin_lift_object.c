#include "dungeon/player/held_item_kind_data.h"
#include "shared/actor_status_flags.h"
#include "shared/game_state.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_actor_callbacks.h"
#include "common.h"
#include "dungeon/player/object/data.h"
#include "shared/game_work.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/item.h"
#include "engine/graphics.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"

#include "dungeon/level.h"
#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"
#include "shared/object_node.h"
#include "shared/pad_state.h"
#include "dungeon/player/action_handlers_data.h"





/* Find a target ahead of the actor and initialize the interaction state. */
s32 try_begin_lift_object(PlayerRecord *action, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor) {
    ActorRecord *target;
    ActorRecord *lifted;
    s32 direction_offset;
    s32 result;
    s32 tail_result;
    s32 target_kind;

    direction_offset = (actor->facing >> 8) & 0xE;
    lifted = get_lift_target_at_tile(
        actor,
        (s16)(sprite->tile_x + dir_step_x[direction_offset >> 1]),
        (s16)(sprite->tile_y + dir_step_y[direction_offset >> 1]));
    action->unk_124 = lifted;
    if (lifted != 0) {
        result = -1;
        /* BYTES: The result is compared as a signed word. Comparing with LIFT_TARGET_NOT_CREATED changes the generated code. */
        if ((s32)lifted <= 0) {
            if (!(lifted->flags14 & 0x80000)) {
                action->message_actor = action->unk_124;
                action->unk_124 = 0;
            } else {
                if (GAME_STATE->dungeon_mode_state == 1) {
                    target_kind = lifted->species;
                    if ((target_kind == 0x39) || (target_kind == 2)) {
                        if (g_game_work.pressed_buttons & PAD_CROSS) {
                            play_sound_if_enabled(0x506);
                            adjust_source_value_and_finalize(action->unk_124, &dungeon_lift_floor_forbidden_tail_message);
                            tail_result = 0;
                        } else {
                            tail_result = 0;
                        }
                        *(s32 *)&held_item_record = 0;
                        action->unk_124 = 0;
                        action->actor.action_callback.player_handler = handle_player_input;
                        return tail_result;
                    }
                }
                target = action->unk_124;
                target->flags1C |= ACTOR_LIFTED;
                actor->flags1C |= ACTOR_CARRYING;
                ((ActorRecord *)action->unk_124)->target = actor;
                append_packed_action_record(actor, 0x20, 0, 0);
                play_sound_if_enabled(0x511);
            }
            action->actor.action_id = PLAYER_STATE_LIFT;
            action->actor.action_phase = 0;
            action->actor.action_callback.handler = 0;
            sprite->frameTable = player_lift_frames;
            set_sprite_animation_frame(
                sprite,
                player_lift_frames[VIEW_DIRECTION(actor->facing)],
                0, 1);
            tail_result = 1;
            return tail_result;
        }
        return result;
    }
    action->actor.action_callback.player_handler = handle_player_input;
    result = 0;
    return result;
}
