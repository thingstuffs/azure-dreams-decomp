/* Select a familiar, set its facing and handle commands from the pad or menu. */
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

static __inline__ void focus_on_familiar(ActorRecord *familiar) {
    start_camera_tracking_if_near(NODE_HEADER(familiar), NODE_HEADER(familiar)->position,
                                  CAMERA_FOLLOW_FRAMES, *camera_depth_target);
}

#define OPEN_FAMILIAR_MENU(player, position, sprite, source, open) { \
    s16 slot; \
    slot = (player)->selected_familiar != (player)->actor.tail.player.familiars[COLLAR_SLOT_RED]; \
    (source)->creature.action_param = slot; \
    dungeon_menu_action_state.argument = slot; \
    begin_player_menu_action(&(player)->actor, (position), (sprite), (open)); \
    selected_item_record_alias.subject.item = NULL; \
    (player)->wait_object = NULL; \
    (player)->selected_familiar = NULL; \
    enqueue_script_message_command(); \
}

static __inline__ void finish_familiar_command(PlayerRecord *player, ActorRecord *actor) {
    PlayerActionHandler restore_input_handler;

    enqueue_script_message_command();
    dungeon_floor_flags &= ~FLOOR_MAP_VIEW_HIDDEN;
    if (actor->creature.state_flags & ACTOR_CARRYING) {
        restore_input_handler = handle_carrying_player_input;
    } else {
        restore_input_handler = handle_player_input;
    }
    player->actor.action_callback.player_handler = restore_input_handler;
}

/* Runs familiar command selection: turns the chosen familiar and takes its commands, then hands over to player
 * input, a menu or a recall. */
void update_familiar_command_selection(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite,
                                       ActorRecord *actor) {
    GameWork *game_work = &g_game_work;
    s16 target_x;
    s16 target_y;
    s16 facing;
    ObjectNodeHeader *marker_node;
    s32 candidate_flags;
    ActorRecord **candidate_slot;
    ActorRecord *candidate;
    ActorRecord *preview;
    ActorRecord *command_familiar;

    switch (player->actor.action_phase) {
    case FAMILIAR_COMMAND_OPEN:
        marker_node = create_familiar_selection_marker(&player->selected_familiar);
        player->wait_object = marker_node;
        if (marker_node == NULL) {
            return;
        }
        set_message_mode(MESSAGE_MODE_FAMILIAR_COMMAND);
        call_message_mode_handler();
        if (player->familiar_command_from_menu == FAMILIAR_COMMAND_FROM_PAD) {
            if (GAME_STATE->familiar_slot_state[COLLAR_SLOT_BLUE] == COLLAR_LOCKED) {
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
        facing = resolve_player_input_facing(player->actor.action_count, &player->actor.action_work.player.input_flags,
                                             &player->selected_familiar->creature.facing);
        if (facing != NO_INPUT_ANGLE) {
            player->selected_familiar->creature.facing = facing;
            append_packed_action_record(actor, LOG_ACTION_FAMILIAR_FACING,
                                        player->selected_familiar ==
                                            player->actor.tail.player.familiars[COLLAR_SLOT_BLUE],
                                        FACING_DIRECTION(facing));
        }
        if (player->familiar_command_from_menu == FAMILIAR_COMMAND_FROM_PAD) {
            ActorRecord *current;

            command_familiar = player->selected_familiar;
            if (command_familiar != NULL && (game_work->controller.pressed & PAD_SQUARE)) {
                if ((reject_forbidden_familiar_recall(COLLAR_SLOT_RED) == 0) &&
                    !(actor->creature.state_flags & ACTOR_CARRYING)) {
                    s32 floor_flags;

                    actor->creature.action_param = player->selected_familiar !=
                                                   player->actor.tail.player.familiars[COLLAR_SLOT_RED];
                    selected_item_record_alias.subject.item = NULL;
                    if (check_familiar_deployment_placement(player, position, sprite, &target_x, &target_y,
                                                            selected_item_record_alias.subject.item) != 0) {
                        display_formatted_context_message(dungeon_familiar_collar_lost_command_message);
                    } else {
                        enqueue_script_message_command();
                    }
                    player->wait_object = NULL;
                    begin_familiar_deployment_change(&player->actor, position, sprite, target_x, target_y);
                    floor_flags = dungeon_floor_flags;

                    player->selected_familiar = NULL;
                    dungeon_floor_flags = floor_flags & ~FLOOR_MAP_VIEW_HIDDEN;
                }
                /* Square takes priority even when recall is refused. */
                return;
            }

            if (command_familiar != NULL) {
                if (game_work->controller.pressed & PAD_TRIANGLE) {
                    focus_on_familiar(command_familiar);
                    OPEN_FAMILIAR_MENU(player, position, sprite, actor, create_linked_actor_submenu);
                    return;
                }
                if (game_work->controller.pressed & PAD_CIRCLE) {
                    OPEN_FAMILIAR_MENU(player, position, sprite, actor, open_party_submenu);
                    return;
                }
                if (game_work->controller.pressed & PAD_CROSS) {
                    focus_on_familiar(command_familiar);
                    OPEN_FAMILIAR_MENU(player, position, sprite, actor, create_animated_selection_menu_owner);
                    return;
                }
            }
            /* R2 selects the first familiar and L2 the second. */
            current = player->selected_familiar;
            if ((current == player->actor.tail.player.familiars[COLLAR_SLOT_RED])
                    ? !(game_work->controller.held & PAD_R2)
                    : ((current != player->actor.tail.player.familiars[COLLAR_SLOT_BLUE]) ||
                       !(game_work->controller.held & PAD_L2))) {
                if (game_work->controller.held & (PAD_L2 | PAD_R2)) {
                    candidate_slot = &player->actor.tail.player.familiars[COLLAR_SLOT_RED];
                    if (!(game_work->controller.held & PAD_R2)) {
                        candidate_slot = &player->actor.tail.player.familiars[COLLAR_SLOT_BLUE];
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
        } else {
            preview = player->selected_familiar;
            update_selection_tile_markers(preview, preview->creature.action_flags);
            if (game_work->controller.pressed & (PAD_CIRCLE | PAD_CROSS)) {
                if (game_work->controller.pressed & PAD_CIRCLE) {
                    ActorRecord *cancelled;

                    play_sound_if_enabled(AUDIO_CANCEL);
                    cancelled = player->selected_familiar;
                    cancelled->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
                } else {
                    play_sound_if_enabled(AUDIO_MENU_CONFIRM);
                }
                player->selected_familiar = NULL;
                finish_familiar_command(player, actor);
                update_selection_tile_markers(NULL, 0U);
                return;
            }
        }
        return;
    case FAMILIAR_COMMAND_RESTORE_INPUT:
        player->wait_object = NULL;
        finish_familiar_command(player, actor);
        return;
    default:
        return;
    }
}
