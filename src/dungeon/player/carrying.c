#include "common.h"
#include "sdk/libc.h"
#include "shared/action_log_codes.h"
#include "shared/actor_status_flags.h"
#include "shared/audio_commands.h"
#include "shared/dir_step.h"
#include "shared/direction.h"
#include "shared/dungeon_actor_callbacks.h"
#include "shared/dungeon_floor.h"
#include "shared/dungeon_height_query.h"
#include "shared/dungeon_item_entries.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/game_state.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "shared/item_ids.h"
#include "shared/pad_state.h"
#include "shared/sprite_frame_state.h"
#include "shared/sys_flags.h"
#include "shared/tile_object.h"
#include "engine/graphics.h"
#include "engine/menu.h"
#include "dungeon/actor.h"
#include "dungeon/actor/ability_eligibility.h"
#include "dungeon/actor/effect.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/globals.h"
#include "dungeon/item.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/item/message.h"
#include "dungeon/level.h"
#include "dungeon/level/floor_flags.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/tile_flags.h"
#include "dungeon/menu/state.h"
#include "dungeon/menu_cache_close.h"
#include "dungeon/player.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/player/familiar_frames.h"
#include "dungeon/player/held_item_kind_data.h"
#include "dungeon/player/input.h"
#include "dungeon/player/input_steps.h"
#include "dungeon/player/item.h"
#include "dungeon/player/motion.h"
#include "dungeon/player/object.h"
#include "dungeon/player/object/action_state.h"
#include "dungeon/player/saved_held_item_data.h"
#include "dungeon/system.h"
#include "dungeon/system/random.h"
#include "dungeon/system/random_range.h"
#include "slus.h"

/* Lifting, carrying and putting down an object.
 *
 * Inferred to be one original file, not proven: the routines stand side by side on the disc, and those that others
 * call are called only from near by. */

#define THROW_RELEASE_TICKS 6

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
            begin_familiar_removal_if_aware(&player->actor, motion, sprite, item);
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
        move_carrying_player_forward(player, motion, sprite, actor);
        return;
    case LOG_ACTION_PUT_DOWN:
        begin_put_down_if_space(&player->actor, motion, sprite, actor);
        return;
    case LOG_ACTION_JUMP_OR_THROW:
        start_carried_throw(player, motion, sprite, actor);
        return;
    default:
        return;
    }
}

static __inline__ void step_from_pad(PlayerRecord *player, ObjectPosition *motion,
                                     SpriteFrameState *sprite, ActorRecord *actor) {
    player->actor.action_work.player.input_flags &= ~PLAYER_LANDING_DUE;
    if (actor->creature.state_flags & ACTOR_CONFUSED) {
        actor->creature.facing += generate_random_value() & (DIRECTION_MASK << DIRECTION_SHIFT);
    }
    move_carrying_player_forward(player, motion, sprite, actor);
}

/* While carrying, handle pending reactions before taking a command from the log or the pad. */
void handle_carrying_player_input(PlayerRecord *player, ObjectPosition *motion,
                                  SpriteFrameState *sprite, ActorRecord *actor) {
    GameWork *input = &g_game_work;
    s16 hp_delta;

    /* Check for a wake request before resetting the action and centering on the tile. */
    if (player->actor.action_id != ACTOR_STATE_NO_OP &&
        (player->actor.action_work.player.input_flags & PLAYER_WAKE_DUE)) {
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
    if (can_entity_gain_level(actor) &&
        begin_selected_target_level_up(&player->actor, motion, sprite, actor)) {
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

            /* Triangle blocks familiar selection. R2 selects slot zero and wins over L2, which selects slot one. */
            if (!(input->controller.held & PAD_TRIANGLE) && (input->controller.held & (PAD_L2 | PAD_R2)) &&
                begin_familiar_command_selection(player, motion, sprite, (input->controller.held & PAD_R2) == 0,
                                                 FAMILIAR_COMMAND_FROM_PAD)) {
                return;
            }

            /* Triangle turns in place. A move attempt ends input even if the way is blocked. */
            input_angle = resolve_player_input_facing(
                player->actor.action_count, &player->actor.action_work.player.input_flags,
                &actor->creature.facing);
            if (input_angle != NO_INPUT_ANGLE) {
                actor->creature.facing = input_angle;
                if (!(input->controller.held & PAD_TRIANGLE) &&
                    !(player->actor.action_work.player.input_flags & PLAYER_TURNING)) {
                    step_from_pad(player, motion, sprite, actor);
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
                    begin_put_down_if_space(&player->actor, motion, sprite, actor);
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

/* The failed lift pauses when the sprite reaches the strain pose. */
#define LIFT_STRAIN_FRAME 2 /* Freeze the lift animation at the strained pose before the too-heavy message */

/* Finishes the player's lift: goes on to carrying, or lets a struggling creature break free; with nothing lifted,
 * says it is too heavy. */
void update_lift_object(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *animation,
                        PlayerRecord *owner) {
    void *message_start;
    s8 *message_text;
    ActorRecord *message_actor;
    u8 *text_cursor;
    u8 state;
    SpriteFrameState *player_sprite;

    if (player->carried_or_pushed_object != NULL) {
        if (!(animation->flags & SPRITE_ANIM_DONE)) {
            return;
        }

        state = player->actor.action_phase;
        if (state == PLAYER_LIFT_BEGIN) {
            SpriteFrameState *sprite_alias;
            ActorRecord *carried;
            s32 entity_flags;
            s16 wait_roll;

            lift_jitter_offsets[0] = 0;
            lift_jitter_offsets[1] = 0;
            carried = player->carried_or_pushed_object;
            entity_flags = carried->creature.state_flags;
            sprite_alias = animation;
            if (!(entity_flags & ACTOR_PLAYER_SIDE)) {
                if (!(entity_flags & (ACTOR_ASLEEP | ACTOR_PARALYZED | ACTOR_MP_EMPTY))) {
                    wait_roll = random_dungeon_range_16(0, 0x10);
                    sprite_alias = animation;
                    if (wait_roll < 6) {
                        player->actor.action_timer = 16;
                        player->actor.action_phase++;
                        return;
                    }
                }
            }
            player->actor.action_callback.player_handler = handle_carrying_player_input;
            sprite_alias->frameTable = player_carry_frames;
            set_sprite_animation_frame(sprite_alias,
                                       player_carry_frames[VIEW_DIRECTION(owner->actor.creature.facing)],
                                       0, PLAYER_SPRITE_SLOT);
            return;
        }

        if (state == PLAYER_LIFT_STRUGGLE) {
            ActorRecord *entity;
            s32 held_item_word;

            lift_jitter_offsets[0] = (rand() & 0xF) - 8;
            lift_jitter_offsets[1] = (rand() & 0xF) - 8;
            player->actor.action_timer--;
            if (player->actor.action_timer > 0) {
                return;
            }
            play_sound_if_enabled(AUDIO_ATTACK_OR_REACTION);
            display_message_after_actor_name(player->carried_or_pushed_object,
                                             dungeon_lift_object_dislike_tail_message);

            entity = player->carried_or_pushed_object;
            held_item_word = *(s32 *)&held_item_record;
            CLEAR_ITEM_ENTRY(&held_item_record);
            entity->creature.state_flags &= ~ACTOR_LIFTED;
            *(s32 *)&saved_held_item = held_item_word;
            owner->actor.creature.state_flags &= ~ACTOR_CARRYING;
            player->actor.action_phase++;
            return;
        }

        g_dungeon_status.flags |= TURN_PLAYER_ATTACK | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
        advance_party_turn_fractions(owner->actor.creature.next_actor_header);
        advance_non_party_turn_fractions(owner->actor.creature.next_actor_header);
        player_sprite = animation;
        player->actor.action_callback.player_handler = handle_player_input;
        player_sprite->frameTable = player_wait_frames;
        set_sprite_animation_frame(player_sprite,
                                   player_wait_frames[VIEW_DIRECTION(owner->actor.creature.facing)],
                                   0, PLAYER_SPRITE_SLOT);
        return;
    }

    state = player->actor.action_phase;
    if (state == PLAYER_LIFT_BEGIN) {
        if (animation->frame_index < LIFT_STRAIN_FRAME) {
            return;
        }
        animation->flags |= SPRITE_ANIM_PAUSED;
        player->actor.action_timer = 16;
        player->actor.action_phase++;
        return;
    }

    player->actor.action_timer--;
    if (player->actor.action_timer > 0) {
        return;
    }
    animation->flags &= ~SPRITE_ANIM_PAUSED;
    play_sound_if_enabled(AUDIO_REFUSED);

    text_cursor = get_unused_text_buffer();
    message_actor = player->message_actor;
    message_start = text_cursor;
    text_cursor = append_entity_display_text(message_actor, message_start);
    message_text = message_start;
    clear_byte_and_advance(expand_text_control_codes(dungeon_lift_object_too_heavy_tail_message, text_cursor));
    display_text_with_fullwidth_adjustment(message_text);
    player_sprite = animation;
    player->actor.action_callback.player_handler = handle_player_input;
    player_sprite->frameTable = player_wait_frames;
    set_sprite_animation_frame(player_sprite,
                               player_wait_frames[VIEW_DIRECTION(owner->actor.creature.facing)],
                               0, PLAYER_SPRITE_SLOT);
}

/* Check clearance ahead for a familiar or find floor space for an item before starting and logging the put-down. */
void begin_put_down_if_space(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    u32 can_put_down;
    s16 place_x;
    s16 place_y;
    s16 place_height;
    s32 direction_index;

    can_put_down = 0;
    if (held_item_record.kind == ITEM_KIND_FAMILIAR) {
        s32 clearance = check_movement_clearance_and_height(actor->creature.facing, sprite, actor, HEIGHT_STEP);
        clearance <<= 16;
        can_put_down = clearance > 0;
    } else if (is_next_tile_blocked_or_without_floor(position->x.w.i, position->y.w.i, actor->creature.ground_height,
                                                     actor->creature.facing) == 0) {
        direction_index = FACING_DIRECTION(actor->creature.facing);
        if (find_valid_floor_item_position(sprite->tile_x + dir_step_x[direction_index],
                                           sprite->tile_y + dir_step_y[direction_index], actor->creature.ground_height,
                                           &place_x, &place_y, &place_height) != 0) {
            can_put_down = 1;
        }
    }
    if (can_put_down != 0) {
        body->action_id = PLAYER_STATE_PUT_DOWN;
        body->action_phase = 0;
        body->action_callback.handler = NULL;
        sprite->frameTable = player_put_down_frames;
        set_sprite_animation_frame(sprite, player_put_down_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                   PLAYER_SPRITE_SLOT);
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        append_packed_action_record(actor, LOG_ACTION_PUT_DOWN, 0, 0);
    }
}
