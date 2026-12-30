
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/game_state.h"
#include "dungeon/system/random.h"
#include "engine/menu.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "shared/sys_flags.h"
#include "shared/tile_object.h"
#include "dungeon/menu/state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/player.h"
#include "dungeon/player/item.h"
#include "dungeon/player/motion.h"
#include "dungeon/player/position.h"
#include "dungeon/player/state.h"
#include "dungeon/data.h"

#include "dungeon/player/input.h"
#include "dungeon/menu_cache_close.h"
#include "slus.h"
#include "dungeon/player/object.h"

#include "dungeon/player/object/action_state.h"
#include "engine/graphics.h"
#include "engine/resource.h"
#include "dungeon/player/button_latch_data.h"
#include "shared/actor_status_flags.h"
#include "shared/pad_state.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/player/action_handlers_data.h"
#include "shared/action_log_codes.h"
#include "dungeon/player/input_steps.h"
#include "dungeon/level/floor_flags.h"

enum {
    SCRIPT_POSE_FIRST_FRAME = 2,
    PLAYER_IDLE_LIMIT = 60
};

/* Off screen the present animation counts as done. */
static __inline__ void start_wait_frames_if_done(SpriteFrameState *sprite, const ActorRecord *actor) {
    if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
        start_player_frames(sprite, player_wait_frames, actor);
    }
}

static __inline__ void reset_player_at_tile(ActorRecord *body, ObjectPosition *position,
                                            SpriteFrameState *sprite) {
    body->action_id = ACTOR_STATE_NO_OP;
    body->action_work.player.input_flags &= ~PLAYER_WAKE_DUE;
    sprite->flags &= ~SPRITE_ANIM_PAUSED;
    body->action_phase = 0;
    body->action_data.halves.low = 0;
    position->velocity_y.v = 0;
    position->velocity_x.v = 0;
    set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
}

/* The player already faces the recorded direction. Keep the command code
 * available to move_player_forward for the scripted variants. */
static __inline__ void dispatch_player_command(PlayerRecord *player, ObjectPosition *motion,
                                               SpriteFrameState *sprite, ActorRecord *actor,
                                               const ActionLogEntry *command) {
    u16 familiar_slot;
    DungeonItemEntry *item;
    u32 slot;

    active_actor_command_code = command->action & LOG_ACTION_CODE_MASK;
    switch (active_actor_command_code) {
    default:
        return;
    case LOG_ACTION_MOVE:
    case LOG_ACTION_MOVE_IN_PLACE:
    case LOG_ACTION_MOVE_BACK:
    case LOG_ACTION_MOVE_FAST:
    case LOG_ACTION_MOVE_WAKE:
        move_player_forward(player, motion, sprite, actor);
        return;
    case LOG_ACTION_WAIT:
        begin_player_wait_turn(&player->actor, motion, sprite, actor);
        return;
    case LOG_ACTION_ATTACK:
        begin_front_tile_attack(player, motion, sprite, actor);
        return;
    case LOG_ACTION_LIFT:
        try_begin_lift_object(player, motion, sprite, actor);
        return;
    case LOG_ACTION_JUMP_OR_THROW:
        begin_player_jump(&player->actor, motion, sprite, actor);
        return;

    case LOG_ACTION_USE_ITEM:
        /* The next entry holds a target item slot or zero. Retry both entries on failure. */
        if (dispatch_selected_item_use(player, command->payload & LOG_VALUE_MASK,
                                       command[1].payload & LOG_VALUE_MASK) < 0) {
            step_back_action_log();
            return;
        }
        advance_action_log_cursor(); /* Skip the second entry. */
        return;
    case LOG_ACTION_USE_ON_FAMILIAR: {
        u8 item_payload = command->payload;

        familiar_slot = logged_familiar_slot(item_payload);
        if (dispatch_dungeon_category_action(
                player->actor.tail.player.familiars[familiar_slot],
                select_item_record_pointer(item_payload & LOG_VALUE_MASK), ITEM_ACTION_ON_FAMILIAR, NULL) >= 0) {
            return;
        }
        step_back_action_log();
        return;
    }
    case LOG_ACTION_HOLD_ITEM:
        begin_holding_item(player, motion, sprite,
                           select_item_record_pointer(command->payload & LOG_VALUE_MASK));
        return;

    /* A call names an item in the log. A return uses the item bound to the slot. */
    case LOG_ACTION_FAMILIAR_CALL:
        item = select_item_record_pointer(command->payload & LOG_VALUE_MASK);
        slot = logged_familiar_slot(command->payload);
        request_familiar_deployment_change(player, motion, sprite, item, slot);
        return;
    case LOG_ACTION_FAMILIAR_RETURN:
        /* BYTES: The helper gives the same slot but compiles to other code in the return case. */
        slot = command->payload;
        slot &= LOG_FAMILIAR_MASK;
        slot >>= LOG_FAMILIAR_SHIFT;
        item = player->familiar_items[slot];
        request_familiar_deployment_change(player, motion, sprite, item, slot);
        return;

    /* Facing and formation use three direction bits. Behavior and action use five value bits. */
    case LOG_ACTION_FAMILIAR_FACING: {
        u8 facing_payload = command->payload;

        familiar_slot = logged_familiar_slot(facing_payload);
        set_linked_actor_octant_facing(familiar_slot, facing_payload & LOG_DIRECTION_MASK);
        return;
    }
    case LOG_ACTION_FAMILIAR_BEHAVIOR: {
        u8 behavior_payload = command->payload;

        familiar_slot = logged_familiar_slot(behavior_payload);
        set_familiar_ai_mode(familiar_slot, behavior_payload & LOG_VALUE_MASK);
        return;
    }
    case LOG_ACTION_FAMILIAR_ACTION: {
        u8 action_payload = command->payload;

        familiar_slot = logged_familiar_slot(action_payload);
        set_linked_actor_pending_value(familiar_slot, action_payload & LOG_VALUE_MASK);
        return;
    }
    case LOG_ACTION_FAMILIAR_FORMATION: {
        u8 formation_payload = command->payload;

        familiar_slot = logged_familiar_slot(formation_payload);
        set_familiar_formation_offset(familiar_slot, formation_payload & LOG_DIRECTION_MASK);
        return;
    }

    case LOG_ACTION_FREE_OR_RETURN: {
        DungeonItemEntry *familiar_item =
            select_item_record_pointer(command->payload & LOG_VALUE_MASK);

        if (familiar_item->flags & ITEM_IN_USE) {
            begin_familiar_removal_if_aware(&player->actor, motion, sprite, familiar_item);
        } else {
            begin_familiar_summoning(player, motion, sprite, familiar_item);
        }
        return;
    }
    case LOG_ACTION_FUSE_FAMILIARS:
        /* This command selects the familiar fusion state. */
        begin_player_familiar_fusion(&player->actor, motion, sprite, actor);
        return;

    case LOG_ACTION_POSE:
        player->actor.action_timer = command->payload & LOG_SCRIPT_VALUE_MASK;
        begin_player_directed_pose(player, motion, sprite,
                                   player_facing_camera_direction_frames, SCRIPT_POSE_FIRST_FRAME);
        return;
    case LOG_ACTION_CALL_HANDLER:
        actor_command_handlers[command->payload & LOG_SCRIPT_VALUE_MASK]();
        return;
    }
}

static __inline__ void step_from_pad(PlayerRecord *player, ObjectPosition *motion,
                                     SpriteFrameState *sprite, ActorRecord *actor) {
    player->actor.action_work.player.input_flags &= ~PLAYER_LANDING_DUE;
    if (actor->creature.state_flags & ACTOR_CONFUSED) {
        actor->creature.facing += generate_random_value() & (DIRECTION_MASK << DIRECTION_SHIFT);
    }
    move_player_forward(player, motion, sprite, actor);
}

/* The turn controller calls this before the handler for the selected action, and the idle pose calls it too.
 * Give pending reactions priority, then take a command from the log or the pad. */
void handle_player_input(PlayerRecord *player, ObjectPosition *motion,
                         SpriteFrameState *sprite, ActorRecord *actor) {
    s16 hp_delta;
    u16 input_flags;
    u8 action_state = player->actor.action_id;
    GameWork *input = &g_game_work;

    /* Check for a wake before resetting motion. The idle pose skips both. */
    if (action_state != ACTOR_STATE_NO_OP) {
        if (action_state != PLAYER_STATE_IDLE_POSE) {
            if (player->actor.action_work.player.input_flags & PLAYER_WAKE_DUE) {
                begin_wake_nearby_monsters(&player->actor, motion, sprite, actor);
                return;
            }
            reset_player_at_tile(&player->actor, motion, sprite);
        }
        player->actor.action_timer = 0;
        select_floor_entry_under_player(sprite, actor);
    }

    /* Damage takes this update. Healing still allows another action. */
    g_dungeon_status.flags &= ~TURN_FAST;
    hp_delta = actor->creature.hp_delta;
    if ((hp_delta < 0) || (player->damage_reaction_flags & PLAYER_DAMAGE_REACTION_DUE)) {
        begin_player_damage_reaction(player, motion, sprite, actor);
        return;
    }
    if (hp_delta > 0) {
        apply_pending_byte_increase(&player->actor, motion, sprite, actor);
    }

    /* Dodge, landing and sleep take precedence over level-up and pickup. */
    if (actor->creature.property_flags & ACTOR_ATTACK_DODGED) {
        begin_player_dodge(player, motion, sprite, actor);
        return;
    }
    if (!(player->actor.action_work.player.input_flags & PLAYER_ON_GROUND)) {
        begin_player_landing(&player->actor, motion, sprite, actor);
        return;
    }
    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        begin_player_sleep_action(player, motion, sprite, actor);
        return;
    }
    if (can_entity_gain_level(actor) &&
        begin_selected_target_level_up(&player->actor, motion, sprite, actor)) {
        return;
    }

    input_flags = player->actor.action_work.player.input_flags;
    if (input_flags & PLAYER_PICKUP_DUE) {
        begin_player_pickup_animation(player, motion, sprite, actor);
        return;
    }

    /* Held input skips commands but still allows the landing and wait frames. */
    if (!(g_dungeon_status.flags & TURN_INPUT_HELD)) {
        u16 log_flags;
        s16 input_angle;

        if (actor->creature.state_flags & ACTOR_PARALYZED) {
            handle_paralyzed_player(player, motion, sprite, actor, input);
            return;
        }

        log_flags = GAME_STATE->log.head.flags;
        if (log_flags & LOG_PLAYBACK) {
            ActionLogEntry *command;

            /* Playback bypasses the tile prompt and the pending landing animation. */
            player->actor.action_work.player.input_flags = input_flags & ~PLAYER_LANDING_DUE;

            if (input_flags & PLAYER_ON_MENU_TILE) {
                player->actor.action_work.player.input_flags =
                    input_flags & ~(PLAYER_LANDING_DUE | PLAYER_ON_MENU_TILE);
            }
            command = read_next_action_log_entry();
            if (command == NULL) {
                return;
            }

            /* On a mismatch, turn one octant and retry the command on a later update. */
            input_angle = (command->action & DIRECTION_MASK) << DIRECTION_SHIFT;
            actor->creature.facing &= ANGLE_MASK;
            if (actor->creature.facing != input_angle) {
                /* Extend bit 11 of both angles through bit 15. */
                /* BYTES: A helper gives the same values but compiles to other code. */
                actor->creature.facing = (actor->creature.facing & ANGLE_HALF_TURN)
                                             ? (actor->creature.facing | FACING_SIGN_BITS)
                                             : (actor->creature.facing & (ANGLE_HALF_TURN - 1));
                input_angle = (input_angle & ANGLE_HALF_TURN) ? (input_angle | FACING_SIGN_BITS)
                                                              : (input_angle & (ANGLE_HALF_TURN - 1));
                step_toward_facing(actor, input_angle);
                step_back_action_log(); /* Undo one repeat or cursor advance for the retry. */
            } else {
                dispatch_player_command(player, motion, sprite, actor, command);
                return;
            }
        } else {

            active_actor_command_code = 0;

            /* The latch prevents repeated title requests on a demo floor. */
            if (log_flags & LOG_DEMO_FLOOR) {
                if (dungeon_button_latch == 0) {
                    dungeon_button_latch = 1;
                    request_scene_dispatch_state(SCENE_TITLE);
                }
                return;
            }

            if (has_action_input_without_modifier() != 0) {
                player->actor.action_data.halves.low = 0;
            }

            /* The pending prompt of a floor marker (elevator, way out) takes priority over the Square menu. */
            if ((player->actor.action_work.player.input_flags & PLAYER_ON_MENU_TILE) &&
                has_pending_actor_or_turn_action(actor) == 0 &&
                !(g_dungeon_status.flags & TURN_INPUT_HELD)) {
                player->actor.action_work.player.input_flags &= ~PLAYER_ON_MENU_TILE;
                if (get_floor_marker_kind_at_tile(sprite->tile_x, sprite->tile_y) != FLOOR_MARKER_NONE) {
                    begin_player_menu_action(&player->actor, motion, sprite,
                                             create_cached_elevator_notice);
                    return;
                }
            }
            if (input->controller.held & PAD_SQUARE) {
                begin_player_menu_action(&player->actor, motion, sprite,
                                         &create_selection_menu_with_saved_value);
                return;
            }

            /* Triangle blocks familiar commands. R2 wins over L2 and chooses slot zero. */
            if (!(input->controller.held & PAD_TRIANGLE) && (input->controller.held & (PAD_L2 | PAD_R2)) &&
                begin_familiar_command_selection(player, motion, sprite, (input->controller.held & PAD_R2) == 0,
                                                 FAMILIAR_COMMAND_FROM_PAD)) {
                return;
            }

            /* Triangle turns in place. If no move begins, the buttons still count. */
            input_angle = resolve_player_input_facing(
                player->actor.action_count, &player->actor.action_work.player.input_flags,
                &actor->creature.facing);
            if (input_angle != NO_INPUT_ANGLE) {
                actor->creature.facing = input_angle;
                if (!(input->controller.held & PAD_TRIANGLE) &&
                    !(player->actor.action_work.player.input_flags & PLAYER_TURNING)) {
                    step_from_pad(player, motion, sprite, actor);
                    if (player->actor.action_id != ACTOR_STATE_NO_OP) {
                        return;
                    }
                } else {
                    player->actor.action_timer = 0;
                }
            }

            /* Check for a wait before Cross can request an attack or, with Circle, a lift. */
            if ((input->controller.held & WAIT_BUTTONS) == WAIT_BUTTONS) {
                player->actor.action_work.player.input_flags &= ~PLAYER_LANDING_DUE;
                begin_player_wait_turn(&player->actor, motion, sprite, actor);
                return;
            }

            /* A menu can leave Cross latched until the button is released. */
            if (player->actor.action_work.player.input_flags & PLAYER_CROSS_HELD) {
                if (!(input->controller.held & PAD_CROSS)) {
                    player->actor.action_work.player.input_flags &= ~PLAYER_CROSS_HELD;
                }
            } else if (input->controller.held & PAD_CROSS) {
                player->actor.action_work.player.input_flags &= ~PLAYER_LANDING_DUE;
                if (!(input->controller.held & PAD_CIRCLE)) {
                    /* Never taken: begin_front_tile_attack returns zero at both exits. */
                    if (begin_front_tile_attack(player, motion, sprite, actor) != 0) {
                        start_wait_frames_if_done(sprite, actor);
                    }
                    return;
                }
                if (try_begin_lift_object(player, motion, sprite, actor) != 0) {
                    return;
                }
            }

            /* A scripted scene keeps the player from the idle pose. This branch starts without playback. */
            if (GAME_STATE->log.head.flags & (LOG_SCRIPTED_SCENE | LOG_PLAYBACK)) {
                player->actor.action_data.halves.low = 0;
            }
            if (player->actor.action_id == ACTOR_STATE_NO_OP) {
                if (++player->actor.action_data.halves.low > PLAYER_IDLE_LIMIT) {
                    player->actor.action_data.halves.low = PLAYER_IDLE_LIMIT;
                    enter_idle_timeout_pose(&player->actor, motion, sprite, actor);
                    return;
                }
            }
        }
    }

    if (player->actor.action_work.player.input_flags & PLAYER_LANDING_DUE) {
        player->actor.action_work.player.input_flags &= ~PLAYER_LANDING_DUE;
        start_player_frames(sprite, player_landing_direction_frames, actor);
    }

    /* A landing frame clears SPRITE_ANIM_DONE. The sprite may still be offscreen. */
    start_wait_frames_if_done(sprite, actor);
}
