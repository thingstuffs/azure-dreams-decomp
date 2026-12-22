#include "slus.h"
#include "shared/game_state.h"
#include "dungeon/effect/screen.h"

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


/* BYTES: request_familiar_deployment_change needs an s16 return declaration. */
s32 check_familiar_deployment_placement(void *actor, void *unused, SpriteFrameState *sprite,
                                       s16 *out_x, s16 *out_y, DungeonItemEntry *item);
#include "dungeon/menu_cache_linked_actor.h"
#include "dungeon/player/menu_action_data.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/pad_state.h"
extern M2C_UNK D_80023C58;
extern M2C_UNK D_80088904;


enum FamiliarCommandPhase {
    FAMILIAR_COMMAND_OPEN = 0,
    FAMILIAR_COMMAND_INPUT = 1,
    FAMILIAR_COMMAND_RESTORE_INPUT = 2,
};

/* Updates the selection, handles dungeon input, and restores the actor callback on exit. */
void update_familiar_command_selection(PlayerRecord *state, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_ptr) {
    ActorRecord *actor = actor_ptr;
    GameWork *dungeon_state = &g_game_work;
    s16 action_id;
    s16 action_arg;
    s16 selection_code;
    s16 slot_index;
    s32 selection_result;
    void *selection_ready;
    s32 candidate_flags;
    s32 phase;
    ActorRecord **candidate_slot;
    ActorRecord *candidate;
    ActorRecord *preview;
    ActorRecord *selection_data;
    ActorRecord *selection;
    ActorActionHandler callback_2;

    phase = state->actor.action_phase;
    switch (phase) {
    case FAMILIAR_COMMAND_OPEN:
        selection_ready = create_familiar_selection_marker(&state->selected_familiar);
        state->wait_object = selection_ready;
        if (selection_ready == 0) {
            return;
        }
        set_message_mode(2);
        call_message_mode_handler();
        if (state->familiar_command_from_menu == 0) {
            if (GAME_STATE->carry_player_FA[1] == 0) {
                submit_script_with_registered_context(&D_80088904);
            } else {
                submit_script_with_registered_context(&dungeon_familiar_command_collar_buttons_label_message);
            }
        } else {
            submit_script_with_registered_context(&dungeon_familiar_command_direction_prompt_message);
        }
        state->actor.action_phase = (u8) (state->actor.action_phase + 1);
    /* fallthrough */
    case FAMILIAR_COMMAND_INPUT:
        selection_result = resolve_player_input_facing((state->actor.unk_9E), &state->actor.unk_A0.parts.high, &state->selected_familiar->facing);
        selection_code = (s16) selection_result;
        if (selection_code != 0xFFF) {
            state->selected_familiar->facing = selection_result;
            append_packed_action_record(actor, 0x70, state->selected_familiar == state->actor.tail.player.familiars[1],
                (selection_result << 0x10 >> 0x19) & 7);
        }
        if (state->familiar_command_from_menu == 0) {
            selection_data = state->selected_familiar;
            if (selection_data != NULL && ((dungeon_state->pressed_buttons) & PAD_SQUARE)) {
                if ((reject_forbidden_familiar_recall(0) == 0) && !(actor->flags1C & ACTOR_CARRYING)) {
                    s32 tail_flags;

                    actor->unk_8A = state->selected_familiar != state->actor.tail.player.familiars[0];
                    selected_item_record_alias.item = 0;
                    if ((check_familiar_deployment_placement(state, position, sprite, &action_id, &action_arg,
                            selected_item_record_alias.item) << 0x10) != 0) {
                        display_formatted_context_message(dungeon_familiar_collar_lost_command_message);
                    } else {
                        enqueue_script_message_command();
                    }
                    state->wait_object = NULL;
                    begin_familiar_deployment_change(&state->actor, position, sprite, action_id, (s32) action_arg);
                    tail_flags = dungeon_floor_flags;

                    state->selected_familiar = NULL;
                    dungeon_floor_flags = tail_flags & ~0x2000;
                    return;
                }
            } else {
                if (selection_data != NULL) {
                    if ((dungeon_state->pressed_buttons) & PAD_TRIANGLE) {
                        select_nearby_target_and_initialize_slot(NODE_HEADER(selection_data), NODE_HEADER(selection_data)->position, 8,
                            *camera_depth_target);
                        slot_index = state->selected_familiar != state->actor.tail.player.familiars[0];
                        actor->unk_8A = slot_index;
                        dungeon_menu_action_state.argument = (s32) slot_index;
                        begin_player_menu_action(&state->actor, position, sprite, &familiar_menu_action_data);
                        selected_item_record_alias.item = 0;
                        state->wait_object = NULL;
                        state->selected_familiar = NULL;
                        enqueue_script_message_command();
                        return;
                    }
                    if ((dungeon_state->pressed_buttons) & PAD_CIRCLE) {
                        slot_index = state->selected_familiar != state->actor.tail.player.familiars[0];
                        actor->unk_8A = slot_index;
                        dungeon_menu_action_state.argument = (s32) slot_index;
                        begin_player_menu_action(&state->actor, position, sprite, &D_80023C58);
                        selected_item_record_alias.item = 0;
                        state->wait_object = NULL;
                        state->selected_familiar = NULL;
                        enqueue_script_message_command();
                        return;
                    }
                    if ((dungeon_state->pressed_buttons) & PAD_CROSS) {
                        select_nearby_target_and_initialize_slot(NODE_HEADER(selection_data), NODE_HEADER(selection_data)->position, 8,
                            *camera_depth_target);
                        slot_index = state->selected_familiar != state->actor.tail.player.familiars[0];
                        actor->unk_8A = slot_index;
                        dungeon_menu_action_state.argument = (s32) slot_index;
                        begin_player_menu_action(&state->actor, position, sprite, D_8004F5F4);
                        selected_item_record_alias.item = 0;
                        state->wait_object = NULL;
                        state->selected_familiar = NULL;
                        enqueue_script_message_command();
                        return;
                    }
                }
                selection = state->selected_familiar;
                if ((selection == state->actor.tail.player.familiars[0])
                    ? !(dungeon_state->buttons & PAD_R2)
                    : ((selection != state->actor.tail.player.familiars[1]) || !(dungeon_state->buttons & PAD_L2))) {
                    if (dungeon_state->buttons & (PAD_L2 | PAD_R2)) {
                        candidate_slot = &state->actor.tail.player.familiars[0];
                        if (!(dungeon_state->buttons & PAD_R2)) {
                            candidate_slot = &state->actor.tail.player.familiars[1];
                        }
                        candidate = *candidate_slot;
                        if ((candidate != NULL) && (state->selected_familiar != candidate)) {
                            candidate_flags = candidate->flags1C;
                            if (candidate_flags & ACTOR_PLAYER_AWARE) {
                                if (!(candidate_flags & ACTOR_LIFTED)) {
                                    state->selected_familiar = candidate;
                                    create_actor_status_panel(candidate);
                                    return;
                                }
                            }
                        }
                    } else {
                        state->selected_familiar = NULL;
                        state->actor.action_phase = (u8) (state->actor.action_phase + 1);
                        return;
                    }
                }
            }
        } else {
            preview = state->selected_familiar;
            update_selection_tile_markers(preview, preview->action_flags);
            if ((dungeon_state->pressed_buttons) & (PAD_CIRCLE | PAD_CROSS)) {
                ActorActionHandler callback;

                if ((dungeon_state->pressed_buttons) & PAD_CIRCLE) {
                    play_sound_if_enabled(0x515);
                    selection = state->selected_familiar;
                    selection->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
                } else {
                    play_sound_if_enabled(0x503);
                }
                state->selected_familiar = NULL;
                enqueue_script_message_command();
                dungeon_floor_flags &= ~0x2000;
                if (actor->flags1C & ACTOR_CARRYING) {
                    callback = handle_carrying_player_input;
                } else {
                    callback = handle_player_input;
                }
                state->actor.unk_8C.handler = callback;
                update_selection_tile_markers(NULL, 0U);
                return;
            }
        }
        return;
    case FAMILIAR_COMMAND_RESTORE_INPUT:
        state->wait_object = NULL;
        enqueue_script_message_command();
        dungeon_floor_flags &= ~0x2000;
        if (actor->flags1C & ACTOR_CARRYING) {
            callback_2 = handle_carrying_player_input;
        } else {
            callback_2 = handle_player_input;
        }
        state->actor.unk_8C.handler = callback_2;
        return;
    default:
        return;
    }
}
