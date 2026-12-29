#include "shared/actor_status_flags.h"
#include "shared/game_state.h"
#include "shared/dungeon_actor_callbacks.h"
#include "dungeon/actor.h"
#include "dungeon/player/input.h"
#include "dungeon/menu_cache_close.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/system/random.h"
#include "shared/sys_flags.h"
#include "shared/tile_object.h"
#include "dungeon/menu/state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/item.h"
#include "dungeon/player.h"
#include "dungeon/player/motion.h"
#include "dungeon/player/object.h"
#include "engine/graphics.h"
#include "dungeon/player/item.h"
#include "engine/menu.h"
#include "slus.h"


#include "dungeon/item/actor_target.h"
#include "dungeon/player/object/action_state.h"
#include "dungeon/player/familiar_frames.h"
#include "shared/pad_state.h"
#include "dungeon/actor/state_ids.h"
#include "shared/action_log_codes.h"
#include "shared/direction.h"
#include "dungeon/player/input_steps.h"
#include "dungeon/level/floor_flags.h"

enum {
    THROW_RELEASE_TICKS = 6
};

static __inline__ void start_carried_throw(PlayerRecord *player, ObjectPosition *motion,
                                          SpriteFrameState *sprite, ActorRecord *actor) {
    player->actor.action_timer = THROW_RELEASE_TICKS;
    begin_throw_carried_object(&player->actor, motion, sprite, actor);
}

/* Dispatch one logged action once the player faces the recorded direction. */
static __inline__ void dispatch_carrying_command(PlayerRecord *player, ObjectPosition *motion,
                                                 SpriteFrameState *sprite, ActorRecord *actor,
                                                 const ActionLogEntry *command) {
    DungeonItemEntry *item;
    u16 familiar_slot;

    active_actor_command_code = command->action & LOG_ACTION_CODE_MASK;
    switch (active_actor_command_code) {
    case LOG_ACTION_WAIT:
        begin_player_wait_turn(&player->actor, motion, sprite, actor);
        return;

    case LOG_ACTION_USE_ITEM:
        /* The next entry holds the optional target. Retry the pair on failure. */
        if (dispatch_selected_item_use(player, command->payload & LOG_VALUE_MASK,
                                       command[1].payload & LOG_VALUE_MASK) >= 0) {
            advance_action_log_cursor(); /* Skip the target entry. */
            return;
        }
        step_back_action_log();
        return;
    case LOG_ACTION_USE_ON_FAMILIAR: {
        u8 item_payload = command->payload;

        familiar_slot = logged_familiar_slot(item_payload);
        item = select_item_record_pointer(item_payload & LOG_VALUE_MASK);
        if (dispatch_dungeon_category_action(player->actor.tail.player.familiars[familiar_slot],
                                             item, ITEM_ACTION_ON_FAMILIAR, NULL) < 0) {
            step_back_action_log();
        }
        return;
    }

    /* Call uses the logged item. Return uses the item bound to the slot. */
    case LOG_ACTION_FAMILIAR_CALL:
        item = select_item_record_pointer(command->payload & LOG_VALUE_MASK);
        familiar_slot = logged_familiar_slot(command->payload);
        request_familiar_deployment_change(player, motion, sprite, item, familiar_slot);
        return;
    case LOG_ACTION_FAMILIAR_RETURN:
        familiar_slot = logged_familiar_slot(command->payload);
        item = player->familiar_items[familiar_slot];
        request_familiar_deployment_change(player, motion, sprite, item, familiar_slot);
        return;

    /* Facing and formation take a direction. Behavior and action use all five value bits. */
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

    /* An item already in use requests removal instead of summoning. */
    case LOG_ACTION_FREE_OR_RETURN:
        item = select_item_record_pointer(command->payload & LOG_VALUE_MASK);
        if (item->flags & ITEM_IN_USE) {
            try_begin_familiar_removal(&player->actor, motion, sprite, item);
        } else {
            begin_familiar_summoning(player, motion, sprite, item);
        }
        return;
    case LOG_ACTION_FUSE_FAMILIARS:
        begin_player_familiar_fusion(&player->actor, motion, sprite, actor);
        return;
    case LOG_ACTION_CALL_HANDLER:
        actor_command_handlers[command->payload & LOG_SCRIPT_VALUE_MASK]();
        return;

    case LOG_ACTION_MOVE:
        try_move_carrying_player(player, motion, sprite, actor);
        return;
    case LOG_ACTION_PUT_DOWN:
        try_begin_put_down_carried_object(&player->actor, motion, sprite, actor);
        return;
    case LOG_ACTION_JUMP_OR_THROW:
        start_carried_throw(player, motion, sprite, actor);
        return;
    default:
        return;
    }
}

static __inline__ void try_step_from_pad(PlayerRecord *player, ObjectPosition *motion,
                                         SpriteFrameState *sprite, ActorRecord *actor) {
    player->actor.action_work.player.input_flags &= ~PLAYER_LANDING_DUE;
    if (actor->creature.state_flags & ACTOR_CONFUSED) {
        actor->creature.facing += generate_random_value() & (DIRECTION_MASK << DIRECTION_SHIFT);
    }
    try_move_carrying_player(player, motion, sprite, actor);
}

/* While carrying, handle pending reactions before taking a command from the log or the pad. */
void handle_carrying_player_input(PlayerRecord *player, ObjectPosition *motion,
                                  SpriteFrameState *sprite, ActorRecord *actor) {
    GameWork *input = &g_game_work;
    s16 hp_delta;

    /* Check for a wake request before resetting the action and centering on the tile. */
    if (player->actor.action_id != ACTOR_STATE_NO_OP
        && (player->actor.action_work.player.input_flags & PLAYER_WAKE_DUE)) {
        begin_wake_nearby_monsters(&player->actor, motion, sprite, actor);
        return;
    }
    player->actor.action_id = ACTOR_STATE_NO_OP;
    if (!(actor->creature.property_flags & ACTOR_MOTION_HELD)) {
        select_floor_entry_under_player(sprite, actor);
        motion->velocity_x.v = motion->velocity_y.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
    }
    sprite->flags &= ~SPRITE_ANIM_PAUSED;
    player->actor.action_phase = 0;
    g_dungeon_status.flags &= ~TURN_FAST;

    /* Damage takes this update. Healing still allows a command. */
    hp_delta = actor->creature.hp_delta;
    if ((hp_delta < 0) || (player->damage_reaction_flags & PLAYER_DAMAGE_REACTION_DUE)) {
        begin_player_damage_reaction(player, motion, sprite, actor);
        return;
    }
    if (hp_delta > 0) {
        apply_pending_byte_increase(&player->actor, motion, sprite, actor);
    }

    /* While carrying, clear a miss without starting a dodge. */
    if (actor->creature.property_flags & ACTOR_ATTACK_DODGED) {
        actor->creature.property_flags &= ~ACTOR_ATTACK_DODGED;
    }
    if (!(player->actor.action_work.player.input_flags & PLAYER_ON_GROUND)) {
        begin_player_landing(&player->actor, motion, sprite, actor);
        return;
    }
    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        begin_player_sleep_action(player, motion, sprite, actor);
        return;
    }

    /* The carrying flag decides when to restore ordinary controls. */
    if (!(actor->creature.state_flags & ACTOR_CARRYING)) {
        player->actor.action_callback.player_handler = handle_player_input;
        start_player_frames(sprite, player_wait_frames, actor);
        return;
    }

    if (player->carried_or_pushed_object == NULL) {
        return;
    }

    /* A pending level-up can block commands even before the level changes. */
    if (can_entity_gain_level(actor)
        && begin_selected_target_level_up(&player->actor, motion, sprite, actor)) {
        return;
    }

    if (!(g_dungeon_status.flags & TURN_INPUT_HELD)) {
        s16 input_angle;

        /* Paralysis forces a wait unless Square requests the menu outside playback. */
        if (actor->creature.state_flags & ACTOR_PARALYZED) {
            handle_paralyzed_player(player, motion, sprite, actor, input);
            return;
        }

        if (GAME_STATE->log.head.flags & LOG_PLAYBACK) {
            ActionLogEntry *command;
            u16 input_flags;

            /* Playback clears the pending landing and floor prompt before it reads the log. */
            input_flags = player->actor.action_work.player.input_flags;
            player->actor.action_work.player.input_flags = input_flags & ~PLAYER_LANDING_DUE;
            if (input_flags & PLAYER_ON_MENU_TILE) {
                player->actor.action_work.player.input_flags =
                    input_flags & ~(PLAYER_LANDING_DUE | PLAYER_ON_MENU_TILE);
            }
            command = read_next_action_log_entry();
            if (command == NULL) {
                return;
            }

            /* If the player faces another way, turn one octant and retry this command. */
            input_angle = (command->action & DIRECTION_MASK) << DIRECTION_SHIFT;
            actor->creature.facing &= ANGLE_MASK;
            if (actor->creature.facing != input_angle) {
                /* Extend both 12-bit angles to signed halfwords before comparing them. */
                /* BYTES: A helper gives the same values but compiles to other code. */
                actor->creature.facing = (actor->creature.facing & ANGLE_HALF_TURN)
                    ? (actor->creature.facing | FACING_SIGN_BITS)
                    : (actor->creature.facing & (ANGLE_HALF_TURN - 1));
                input_angle = (input_angle & ANGLE_HALF_TURN)
                    ? (input_angle | FACING_SIGN_BITS)
                    : (input_angle & (ANGLE_HALF_TURN - 1));
                step_toward_facing(actor, input_angle);
                step_back_action_log(); /* Undo one repeat or cursor advance. */
            } else {
                dispatch_carrying_command(player, motion, sprite, actor, command);
                return;
            }
        } else {
            u32 buttons;

            active_actor_command_code = 0;

            /* Check for a floor prompt before the Square menu. */
            if ((player->actor.action_work.player.input_flags & PLAYER_ON_MENU_TILE)
                && has_pending_actor_or_turn_action(actor) == 0
                && !(g_dungeon_status.flags & TURN_INPUT_HELD)) {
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

            /* Triangle blocks familiar selection. R2 selects slot zero and wins over L2, which selects slot one. */
            if (!(input->controller.held & PAD_TRIANGLE)
                && (input->controller.held & (PAD_L2 | PAD_R2))
                && begin_familiar_command_selection(player, motion, sprite,
                                                    (input->controller.held & PAD_R2) ==
                                                        0, FAMILIAR_COMMAND_FROM_PAD)) {
                return;
            }

            /* Triangle turns in place. A move attempt ends input even if the way is blocked. */
            input_angle = resolve_player_input_facing(
                player->actor.action_count, &player->actor.action_work.player.input_flags,
                &actor->creature.facing);
            if (input_angle != NO_INPUT_ANGLE) {
                actor->creature.facing = input_angle;
                if (!(input->controller.held & PAD_TRIANGLE)
                    && !(player->actor.action_work.player.input_flags & PLAYER_TURNING)) {
                    try_step_from_pad(player, motion, sprite, actor);
                    return;
                }
            }

            /* Wait takes priority over either Cross action. */
            buttons = input->controller.held;
            if ((buttons & WAIT_BUTTONS) == WAIT_BUTTONS) {
                player->actor.action_work.player.input_flags &= ~PLAYER_LANDING_DUE;
                begin_player_wait_turn(&player->actor, motion, sprite, actor);
                return;
            }

            /* A menu can latch Cross until release. Cross puts down, Cross + Circle throws. */
            if (player->actor.action_work.player.input_flags & PLAYER_CROSS_HELD) {
                if (!(buttons & PAD_CROSS)) {
                    player->actor.action_work.player.input_flags &= ~PLAYER_CROSS_HELD;
                }
            } else if (buttons & PAD_CROSS) {
                if (!(buttons & PAD_CIRCLE)) {
                    try_begin_put_down_carried_object(&player->actor, motion, sprite, actor);
                    return;
                }
                start_carried_throw(player, motion, sprite, actor);
                return;
            }
        }
    }

    /* Keep the carry pose while input is blocked, while turning, or when idle. */
    start_player_frames(sprite, player_carry_frames, actor);
}
