#include "slus.h"
#include "shared/game_state.h"
#include "dungeon/effect/screen.h"
#include "dungeon/level/floor_flags.h"

struct ObjectPosition;
#include "shared/dungeon_actor_callbacks.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "common.h"
#include "engine/menu.h"
#include "shared/dungeon_floor.h"
#include "shared/game_work.h"
#include "m2c_compat.h"
#include "dungeon/menu/state.h"
#include "dungeon/player.h"
#include "dungeon/player/input.h"
#include "dungeon/item.h"
#include "dungeon/player/motion.h"
#include "dungeon/effect.h"
#include "dungeon/menu.h"
#include "dungeon/system.h"
#include "dungeon/item/message.h"
#include "dungeon/data.h"


#include "dungeon/menu_cache_linked_actor.h"
#include "dungeon/menu_cache_party_menu.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/pad_state.h"
#include "dungeon/effect/camera_follow.h"
#include "shared/action_log_codes.h"
#include "shared/audio_commands.h"


enum FamiliarCommandPhase {
    FAMILIAR_COMMAND_OPEN = 0,
    FAMILIAR_COMMAND_INPUT = 1,
    FAMILIAR_COMMAND_RESTORE_INPUT = 2,
};

/* Updates the selection, handles dungeon input, and restores the actor callback on exit. */
void update_familiar_command_selection(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    GameWork *dungeon_state = &g_game_work;
    s16 action_id;
    s16 action_arg;
    s16 selection_code;
    s16 slot_index;
    void *selection_ready;
    s32 candidate_flags;
    ActorRecord **candidate_slot;
    ActorRecord *candidate;
    ActorRecord *preview;
    ActorRecord *selection_data;
    ActorRecord *selection;
    PlayerActionHandler callback_2;

    switch (player->actor.action_phase) {
    case FAMILIAR_COMMAND_OPEN:
        selection_ready = create_familiar_selection_marker(&player->selected_familiar);
        player->wait_object = selection_ready;
        if (selection_ready == 0) {
            return;
        }
        set_message_mode(2);
        call_message_mode_handler();
        if (player->familiar_command_from_menu == 0) {
            if (GAME_STATE->familiar_slot_state[1] == 0) {
                submit_script_with_registered_context(dungeon_familiar_command_directional_button_message);
            } else {
                submit_script_with_registered_context(dungeon_familiar_command_collar_buttons_label_message);
            }
        } else {
            submit_script_with_registered_context(dungeon_familiar_command_direction_prompt_message);
        }
        player->actor.action_phase++;
    /* fallthrough */
    case FAMILIAR_COMMAND_INPUT:
        selection_code = resolve_player_input_facing(player->actor.action_count, &player->actor.action_work.player.input_flags, &player->selected_familiar->creature.facing);
        if (selection_code != 0xFFF) {
            player->selected_familiar->creature.facing = selection_code;
            append_packed_action_record(actor, LOG_ACTION_FAMILIAR_FACING, player->selected_familiar == player->actor.tail.player.familiars[1],
                (selection_code >> DIRECTION_SHIFT) & DIRECTION_MASK);
        }
        if (player->familiar_command_from_menu == 0) {
            selection_data = player->selected_familiar;
            if (selection_data != NULL && (dungeon_state->pressed_buttons & PAD_SQUARE)) {
                if ((reject_forbidden_familiar_recall(0) == 0) && !(actor->creature.state_flags & ACTOR_CARRYING)) {
                    s32 tail_flags;

                    actor->creature.action_param = player->selected_familiar != player->actor.tail.player.familiars[0];
                    selected_item_record_alias.subject.item = 0;
                    if (check_familiar_deployment_placement(player, position, sprite, &action_id, &action_arg,
                            selected_item_record_alias.subject.item) != 0) {
                        display_formatted_context_message(dungeon_familiar_collar_lost_command_message);
                    } else {
                        enqueue_script_message_command();
                    }
                    player->wait_object = NULL;
                    begin_familiar_deployment_change(&player->actor, position, sprite, action_id, action_arg);
                    tail_flags = dungeon_floor_flags;

                    player->selected_familiar = NULL;
                    dungeon_floor_flags = tail_flags & ~FLOOR_MAP_VIEW_HIDDEN;
                    return;
                }
            } else {
                if (selection_data != NULL) {
                    if (dungeon_state->pressed_buttons & PAD_TRIANGLE) {
                        start_camera_tracking_if_near(NODE_HEADER(selection_data), NODE_HEADER(selection_data)->position, CAMERA_FOLLOW_FRAMES,
                            *camera_depth_target);
                        slot_index = player->selected_familiar != player->actor.tail.player.familiars[0];
                        actor->creature.action_param = slot_index;
                        dungeon_menu_action_state.argument = slot_index;
                        begin_player_menu_action(&player->actor, position, sprite, create_linked_actor_submenu);
                        selected_item_record_alias.subject.item = 0;
                        player->wait_object = NULL;
                        player->selected_familiar = NULL;
                        enqueue_script_message_command();
                        return;
                    }
                    if (dungeon_state->pressed_buttons & PAD_CIRCLE) {
                        slot_index = player->selected_familiar != player->actor.tail.player.familiars[0];
                        actor->creature.action_param = slot_index;
                        dungeon_menu_action_state.argument = slot_index;
                        begin_player_menu_action(&player->actor, position, sprite, open_party_submenu);
                        selected_item_record_alias.subject.item = 0;
                        player->wait_object = NULL;
                        player->selected_familiar = NULL;
                        enqueue_script_message_command();
                        return;
                    }
                    if (dungeon_state->pressed_buttons & PAD_CROSS) {
                        start_camera_tracking_if_near(NODE_HEADER(selection_data), NODE_HEADER(selection_data)->position, CAMERA_FOLLOW_FRAMES,
                            *camera_depth_target);
                        slot_index = player->selected_familiar != player->actor.tail.player.familiars[0];
                        actor->creature.action_param = slot_index;
                        dungeon_menu_action_state.argument = slot_index;
                        begin_player_menu_action(&player->actor, position, sprite, create_animated_selection_menu_owner);
                        selected_item_record_alias.subject.item = 0;
                        player->wait_object = NULL;
                        player->selected_familiar = NULL;
                        enqueue_script_message_command();
                        return;
                    }
                }
                selection = player->selected_familiar;
                if ((selection == player->actor.tail.player.familiars[0])
                    ? !(dungeon_state->buttons & PAD_R2)
                    : ((selection != player->actor.tail.player.familiars[1]) || !(dungeon_state->buttons & PAD_L2))) {
                    if (dungeon_state->buttons & (PAD_L2 | PAD_R2)) {
                        candidate_slot = &player->actor.tail.player.familiars[0];
                        if (!(dungeon_state->buttons & PAD_R2)) {
                            candidate_slot = &player->actor.tail.player.familiars[1];
                        }
                        candidate = *candidate_slot;
                        if ((candidate != NULL) && (player->selected_familiar != candidate)) {
                            candidate_flags = candidate->creature.state_flags;
                            if (candidate_flags & ACTOR_PLAYER_AWARE) {
                                if (!(candidate_flags & ACTOR_LIFTED)) {
                                    player->selected_familiar = candidate;
                                    create_actor_status_panel(candidate);
                                    return;
                                }
                            }
                        }
                    } else {
                        player->selected_familiar = NULL;
                        player->actor.action_phase++;
                        return;
                    }
                }
            }
        } else {
            preview = player->selected_familiar;
            update_selection_tile_markers(preview, preview->creature.action_flags);
            if (dungeon_state->pressed_buttons & (PAD_CIRCLE | PAD_CROSS)) {
                PlayerActionHandler callback;

                if (dungeon_state->pressed_buttons & PAD_CIRCLE) {
                    play_sound_if_enabled(AUDIO_CANCEL);
                    selection = player->selected_familiar;
                    selection->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
                } else {
                    play_sound_if_enabled(AUDIO_MENU_CONFIRM);
                }
                player->selected_familiar = NULL;
                enqueue_script_message_command();
                dungeon_floor_flags &= ~FLOOR_MAP_VIEW_HIDDEN;
                if (actor->creature.state_flags & ACTOR_CARRYING) {
                    callback = handle_carrying_player_input;
                } else {
                    callback = handle_player_input;
                }
                player->actor.action_callback.player_handler = callback;
                update_selection_tile_markers(NULL, 0U);
                return;
            }
        }
        return;
    case FAMILIAR_COMMAND_RESTORE_INPUT:
        player->wait_object = NULL;
        enqueue_script_message_command();
        dungeon_floor_flags &= ~FLOOR_MAP_VIEW_HIDDEN;
        if (actor->creature.state_flags & ACTOR_CARRYING) {
            callback_2 = handle_carrying_player_input;
        } else {
            callback_2 = handle_player_input;
        }
        player->actor.action_callback.player_handler = callback_2;
        return;
    default:
        return;
    }
}
