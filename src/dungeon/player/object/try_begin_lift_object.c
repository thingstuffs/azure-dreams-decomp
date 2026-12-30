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
#include "shared/action_log_codes.h"
#include "shared/monster_ids.h"
#include "shared/audio_commands.h"
#include "dungeon/player.h"

/* Find a target ahead of the actor and initialize the interaction state. */
s32 try_begin_lift_object(PlayerRecord *action, ObjectPosition *unused_position, SpriteFrameState *sprite,
                          ActorRecord *actor) {
    ActorRecord *target;
    ActorRecord *lifted;
    s32 direction_index;
    s32 result;
    s32 tail_result;
    s32 target_kind;

    direction_index = FACING_DIRECTION(actor->creature.facing);
    lifted = take_lift_target_at_tile(
        actor,
        sprite->tile_x + dir_step_x[direction_index],
        sprite->tile_y + dir_step_y[direction_index]);
    action->carried_or_pushed_object = lifted;
    if (lifted != NULL) {
        /* BYTES: actor addresses are negative as signed words; comparing with LIFT_TARGET_NOT_CREATED loads that constant and tests for equality. */
        if ((s32)lifted > 0) {
            return -1;
        }
        if (!(lifted->creature.property_flags & ACTOR_LIFTABLE)) {
            action->message_actor = action->carried_or_pushed_object;
            action->carried_or_pushed_object = NULL;
        } else {
            if (GAME_STATE->dungeon_mode_state == DUNGEON_MODE_FIRST_VISIT) {
                target_kind = lifted->creature.species;
                if ((target_kind == MONSTER_KEWNE_FIRST_VISIT) || (target_kind == MONSTER_KEWNE)) {
                    if (g_game_work.controller.pressed & PAD_CROSS) {
                        play_sound_if_enabled(AUDIO_REFUSED);
                        display_message_after_actor_name(action->carried_or_pushed_object,
                                                         dungeon_lift_floor_forbidden_tail_message);
                        tail_result = 0;
                    } else {
                        tail_result = 0;
                    }
                    CLEAR_ITEM_ENTRY(&held_item_record);
                    action->carried_or_pushed_object = NULL;
                    action->actor.action_callback.player_handler = handle_player_input;
                    return tail_result;
                }
            }
            target = action->carried_or_pushed_object;
            target->creature.state_flags |= ACTOR_LIFTED;
            actor->creature.state_flags |= ACTOR_CARRYING;
            action->carried_or_pushed_object->creature.target = actor;
            append_packed_action_record(actor, LOG_ACTION_LIFT, 0, 0);
            play_sound_if_enabled(AUDIO_PICK_UP);
        }
        action->actor.action_id = PLAYER_STATE_LIFT;
        action->actor.action_phase = PLAYER_LIFT_BEGIN;
        action->actor.action_callback.handler = NULL;
        sprite->frameTable = player_lift_frames;
        set_sprite_animation_frame(
            sprite,
            player_lift_frames[VIEW_DIRECTION(actor->creature.facing)],
            0, PLAYER_SPRITE_SLOT);
        tail_result = 1;
        return tail_result;
    }
    action->actor.action_callback.player_handler = handle_player_input;
    result = 0;
    return result;
}
