#include "common.h"
#include "sdk/libc.h"
#include "shared/action_log_codes.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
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
#include "engine/entity.h"
#include "engine/graphics.h"
#include "engine/menu.h"
#include "dungeon/actor.h"
#include "dungeon/actor/ability_eligibility.h"
#include "dungeon/actor/actor_page.h"
#include "dungeon/actor/effect.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/data.h"
#include "dungeon/globals.h"
#include "dungeon/item.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/item/message.h"
#include "dungeon/level.h"
#include "dungeon/level/floor_flags.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/level/tile.h"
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
#include "dungeon/player/object/data.h"
#include "dungeon/player/position.h"
#include "dungeon/player/saved_held_item_data.h"
#include "dungeon/system.h"
#include "dungeon/system/random.h"
#include "dungeon/system/random_range.h"
#include "slus.h"

/* Actions of the player that go on for several ticks: steps, jumps and landings, lifting, carrying, putting down
 * and throwing, sleep, and the warp to another tile; and the pad and the facing that start and steer them.
 *
 * Inferred to be one original file from its switch tables: they lie on the disc in the order of their routines,
 * and between two of them stands the filling word that the compiler writes only inside a file. */

/* Updates movement toward a target tile and advances the actor's animation state. */
void update_player_height_step(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    s32 phase_or_velocity;
    s32 launch_state;

    switch (body->action_phase) {
    case PLAYER_HOP_BEGIN:
    case PLAYER_HOP_LOW_BEGIN:
    case PLAYER_HOP_HIGH_BEGIN:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            launch_state = body->action_phase;
            if (launch_state == PLAYER_HOP_BEGIN) {
                position->velocity_z.v = WORLD_UNITS(-16);
            } else {
                phase_or_velocity = PLAYER_HOP_LOW_BEGIN;
                if (launch_state != phase_or_velocity) {
                    phase_or_velocity = -0x140000;
                } else {
                    phase_or_velocity = -0x80000;
                }
                position->velocity_z.v = phase_or_velocity;
            }
            advance_party_turn_fractions(actor->creature.next_actor_header);
            advance_non_party_turn_fractions(actor->creature.next_actor_header);
            g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
            body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
            sprite->frameTable = player_height_step_frames;
            set_sprite_animation_frame(sprite, player_height_step_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                       PLAYER_SPRITE_SLOT);
            body->action_phase++;
            play_sound_if_enabled(AUDIO_JUMP);
            return;
        }
    /* fallthrough */
    default:
        return;
    case PLAYER_HOP_MOVE:
    case PLAYER_HOP_LOW_MOVE:
    case PLAYER_HOP_HIGH_MOVE:
        if (g_dungeon_status.movement_frames_left != 0) {
            position->velocity_x.v = (distance_to_tile_center(sprite->tile_x, position->x.w.i) << 16) /
                                     g_dungeon_status.movement_frames_left;
            position->velocity_y.v = (distance_to_tile_center(sprite->tile_y, position->y.w.i) << 16) /
                                     g_dungeon_status.movement_frames_left;
        }
        g_dungeon_status.movement_frames_left--;
        if (g_dungeon_status.movement_frames_left <= 0) {
            g_dungeon_status.movement_frames_left = 0;
            position->velocity_y.v = 0;
            position->velocity_x.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            if (body->action_phase >= PLAYER_HOP_HIGH_BEGIN) {
                sprite->frameTable = player_landing_direction_frames;
                set_sprite_animation_frame(sprite,
                                           player_landing_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                           PLAYER_SPRITE_SLOT);
                body->action_phase++;
                g_dungeon_status.movement_frames_left = 1;
                return;
            }
            if (collect_ground_item(body, position, sprite, actor) > 0) {
                body->action_callback.player_handler = handle_player_input;
            }
            return;
        }
        return;
    case PLAYER_HOP_HIGH_LAND:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            g_dungeon_status.movement_frames_left = 0;
            if (collect_ground_item(body, position, sprite, actor) > 0) {
                body->action_callback.player_handler = handle_player_input;
            }
            return;
        }
        return;
    }
}

/* The player's landing from a fall: a drop of more than 64 units makes the player let go of anything carried and
 * recover longer. */
void update_player_landing_recovery(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite,
                                    ActorRecord *entity) {
    u16 recovery_ticks;
    u16 sprite_flags;
    s32 held_item_word;
    s32 entity_flags;
    s32 object_flags;
    ActorRecord *linked_object;

    switch (player->actor.action_phase) {
    case PLAYER_LANDING_TOUCH_DOWN:
        if (!(player->actor.action_work.player.input_flags & PLAYER_ON_GROUND)) {
            return;
        }
        motion->velocity_z.v = 0;
        if ((entity->creature.ground_height - entity->creature.action_param) >= 0x41) {
            start_camera_shake(8, 0x10);
            if (entity->creature.state_flags & ACTOR_CARRYING) {
                linked_object = player->carried_or_pushed_object;
                held_item_word = *(s32 *)&held_item_record;
                object_flags = linked_object->creature.state_flags;
                CLEAR_ITEM_ENTRY(&held_item_record);
                linked_object->creature.state_flags = object_flags & ~ACTOR_LIFTED;
                entity_flags = entity->creature.state_flags;
                *(s32 *)&saved_held_item = held_item_word;
                entity->creature.state_flags = entity_flags & ~ACTOR_CARRYING;
            }
            recovery_ticks = 12;
            player->actor.action_timer = recovery_ticks;
        } else {
            player->actor.action_timer = 1;
        }
        player->actor.action_phase++;
                /* fall through */
    case PLAYER_LANDING_START:
        if (entity->creature.state_flags & ACTOR_CARRYING) {
            player->actor.action_callback.player_handler = handle_carrying_player_input;
            return;
        }
        sprite->frameTable = player_landing_direction_frames;
        set_sprite_animation_frame(sprite,
                                   player_landing_direction_frames[VIEW_DIRECTION(entity->creature.facing)],
                                   0, PLAYER_SPRITE_SLOT);
        sprite->flags |= SPRITE_ANIM_PAUSED;
        player->actor.action_phase++;
        return;

    case PLAYER_LANDING_RECOVER:
        player->actor.action_timer--;
        if (player->actor.action_timer > 0) {
            return;
        }
        sprite_flags = sprite->flags;
        sprite->flags = sprite_flags & ~SPRITE_ANIM_PAUSED;
        if ((sprite_flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) != 0 || (has_action_input_without_modifier() != 0)) {
            player->actor.action_callback.player_handler = handle_player_input;
        }
        return;
    }
}

/* Advance the entity action through its motion, animation, and linked-child effects. */
void update_player_jump(PlayerRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {
    s16 throw_distance;
    s32 entity_flags;
    s32 direction;
    ActorRecord *child;
    SpriteFrameState *anim_sprite;
    u8 *frames;

    switch (action->actor.action_phase) {
    case PLAYER_JUMP_TAKE_OFF:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            motion->velocity_z.v = WORLD_UNITS(-22);
            if (entity->creature.state_flags & ACTOR_CARRYING) {
                sprite->frameTable = player_carry_jump_direction_frames;
            } else {
                sprite->frameTable = player_jump_direction_frames;
            }
            anim_sprite = sprite;
            direction = VIEW_DIRECTION(entity->creature.facing);
            frames = anim_sprite->frameTable;
            set_sprite_animation_frame(anim_sprite, frames[direction], 0, PLAYER_SPRITE_SLOT);
            action->actor.action_phase++;
        }
        return;
    case PLAYER_JUMP_AIRBORNE:
        action->actor.action_timer++;
        if ((action->actor.action_work.player.input_flags & PLAYER_ON_GROUND) && (action->actor.action_timer >= 4)) {
            u8 *animations;
            s32 update_direction;

            motion->velocity_z.v = 0;
            if (entity->creature.state_flags & ACTOR_CARRYING) {
                action->actor.action_callback.player_handler = handle_carrying_player_input;
            } else {
                anim_sprite = sprite;
                animations = player_throw_followup_frames;
                anim_sprite->frameTable = animations;
                update_direction = VIEW_DIRECTION(entity->creature.facing);
                set_sprite_animation_frame(anim_sprite, animations[update_direction], 0, PLAYER_SPRITE_SLOT);
            }
            action->actor.action_phase++;
            return;
        }

        if ((entity->creature.state_flags & (ACTOR_THROW_ACTIVE | ACTOR_CARRYING)) == ACTOR_CARRYING) {
            if (!(GAME_STATE->log.head.flags & LOG_PLAYBACK)) {
                throw_distance = measure_distance_and_check_barong_catch(entity->creature.facing, motion, sprite,
                                                                         PLAYER_THROW_SCAN_TILES);
                if (throw_distance != 0) {
                    s32 held_item_word;

                    child = action->carried_or_pushed_object;
                    child->creature.state_flags |= ACTOR_THROW_ACTIVE;
                    entity->creature.state_flags |= ACTOR_THROW_ACTIVE;
                    action->carried_or_pushed_object->creature.action_param = throw_distance;
                    action->carried_or_pushed_object->creature.accuracy = 0x78;
                    action->carried_or_pushed_object->creature.attack_bonus = 2;
                    append_packed_action_record(entity, LOG_ACTION_JUMP_OR_THROW, action->actor.action_timer, 0);

                    entity->creature.state_flags &= ~ACTOR_CARRYING;
                    held_item_word = *(s32 *)&held_item_record;
                    CLEAR_ITEM_ENTRY(&held_item_record);
                    g_dungeon_status.activity_counts.parts.pending_action_count++;
                    sprite->frameTable = player_throw_release_direction_frames;
                    *(s32 *)&saved_held_item = held_item_word;
                    set_sprite_animation_frame(
                        sprite, player_throw_release_direction_frames[VIEW_DIRECTION(entity->creature.facing)],
                        PLAYER_THROW_RELEASE_FRAME, PLAYER_SPRITE_SLOT);
                    play_sound_if_enabled(AUDIO_THROW);
                    return;
                }
            }
        }
        return;
    case PLAYER_JUMP_RECOVER:
        anim_sprite = sprite;
        if ((anim_sprite->flags & SPRITE_ANIM_DONE) &&
            ((s16)g_dungeon_status.activity_counts.parts.pending_action_count == 0)) {
            entity_flags = entity->creature.state_flags;
            if (entity_flags & ACTOR_THROW_ACTIVE) {
                entity->creature.state_flags = entity_flags & ~ACTOR_THROW_ACTIVE;
                g_dungeon_status.flags |= TURN_PLAYER_ATTACK | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
                advance_party_turn_fractions(entity->creature.next_actor_header);
                advance_non_party_turn_fractions(entity->creature.next_actor_header);
            }
            action->actor.action_callback.player_handler = handle_player_input;
        }
    }
}

/* Install the player controller selected by the carrying flag and return it to the caller. */
PlayerActionHandler advance_turn_fractions_and_set_input_handler(
    ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor) {
    PlayerActionHandler next_ptr;
    advance_party_turn_fractions(actor->creature.next_actor_header);
    advance_non_party_turn_fractions(actor->creature.next_actor_header);
    g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
    if (actor->creature.state_flags & ACTOR_CARRYING) {
        next_ptr = handle_carrying_player_input;
    } else {
        next_ptr = handle_player_input;
    }
    body->action_callback.player_handler = next_ptr;
    return next_ptr;
}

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
        begin_wake_sleepers_by_room_index(&player->actor, motion, sprite, actor);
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
            ActorRecord *carried;
            s32 entity_flags;
            s16 wait_roll;

            lift_jitter_offsets[0] = 0;
            lift_jitter_offsets[1] = 0;
            carried = player->carried_or_pushed_object;
            entity_flags = carried->creature.state_flags;
            if (!(entity_flags & ACTOR_PLAYER_SIDE)) {
                if (!(entity_flags & (ACTOR_ASLEEP | ACTOR_PARALYZED | ACTOR_MP_EMPTY))) {
                    wait_roll = random_dungeon_range_16(0, 0x10);
                    if (wait_roll < 6) {
                        player->actor.action_timer = 16;
                        player->actor.action_phase++;
                        return;
                    }
                }
            }
            player->actor.action_callback.player_handler = handle_carrying_player_input;
            animation->frameTable = player_carry_frames;
            set_sprite_animation_frame(animation,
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

/* ActorRecord.action_phase of PLAYER_STATE_PUT_DOWN. */
enum PlayerPutDownPhase {
    PLAYER_PUT_DOWN_RELEASE = 0, /* wait for the frame that lets the object go */
    PLAYER_PUT_DOWN_FINISH = 1, /* wait for the end of the frames, then end the turn */
    PLAYER_PUT_DOWN_DONE = 2, /* nothing */
};

/* Runs the player's put-down: releases the carried object at the animation's cue, then gives control back when the
 * animation ends. */
void update_put_down_carried_object(PlayerRecord *action, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                    ActorRecord *actor) {
    u16 tile_flags;
    s32 sound_id;
    s32 state;
    s32 held_item_word;
    ActorRecord *target;
    ActorRecord *carried_object;

    state = action->actor.action_phase;
    if (state != PLAYER_PUT_DOWN_FINISH) {
        if (state >= PLAYER_PUT_DOWN_DONE) {
            return;
        }
        if (state == PLAYER_PUT_DOWN_RELEASE) {
            if (find_first_sprite_attachment_by_id(sprite->source, 0) == NULL) {
                target = action->carried_or_pushed_object;
                player_put_down_target = target;
                /* The carried kind byte is -1 on a dropped-item body: read it signed. */
                if ((s8)target->creature.species <= 0) {
                    player_put_down_target = NULL;
                }
                carried_object = action->carried_or_pushed_object;
                carried_object->creature.state_flags &= ~ACTOR_LIFTED;
                actor->creature.state_flags &= ~ACTOR_CARRYING;
                get_offset_map_cell_value_and_flags(sprite->tile_x, sprite->tile_y,
                                                    FACING_DIRECTION(actor->creature.facing), &tile_flags);
                sound_id = AUDIO_PUT_DOWN;
                if (tile_flags & TILE_HOVER_ONLY) {
                    sound_id = AUDIO_SPLASH;
                }
                play_sound_if_enabled(sound_id);
                held_item_word = (*(s32 *)&held_item_record);
                CLEAR_ITEM_ENTRY(&held_item_record);
                *(s32 *)&saved_held_item = held_item_word;
                action->actor.action_phase++;
            }
        }
    } else {
        if (sprite->flags & SPRITE_ANIM_DONE) {
            action->actor.action_phase = PLAYER_PUT_DOWN_DONE;
            g_dungeon_status.flags |= TURN_PLAYER_ATTACK | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
            advance_party_turn_fractions(actor->creature.next_actor_header);
            advance_non_party_turn_fractions(actor->creature.next_actor_header);
            if (player_put_down_target != NULL) {
                player_put_down_target->creature.pending_turn_updates = 0;
            }
            action->actor.action_callback.player_handler = handle_player_input;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }
    }
}

/* Start the player's throw: set PLAYER_STATE_THROW, play the throw sound, clear PLAYER_ON_GROUND and record the
 * action in the log. */
void begin_throw_carried_object(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                                ActorRecord *actor) {
    body->action_id = PLAYER_STATE_THROW;
    body->action_phase = PLAYER_THROW_JUMP;
    body->action_callback.handler = NULL;
    play_sound_if_enabled(AUDIO_THROW);
    body->action_work.player.input_flags &= ~PLAYER_ON_GROUND;
    append_packed_action_record(actor, LOG_ACTION_JUMP_OR_THROW, body->action_timer, 0);
}

/* Runs the player's throw: jumps, throws the carried object if the path allows, lands, then ends the turn's action
 * and gives back control, with or without the object. */
void update_throw_carried_object(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *animation,
                                 ActorRecord *entity) {
    s32 direction;
    s16 throw_distance;
    SpriteFrameState *init_anim;
    s32 init_entry;
    u8 *frames;

    switch (player->actor.action_phase) {
    case PLAYER_THROW_JUMP:
        init_anim = animation;
        motion->velocity_z.v = WORLD_UNITS(-22);
        init_anim->frameTable = player_carry_jump_direction_frames;

        init_entry = VIEW_DIRECTION(entity->creature.facing);
        set_sprite_animation_frame(init_anim, player_carry_jump_direction_frames[init_entry], 0, PLAYER_SPRITE_SLOT);
        player->actor.action_phase++;
        return;

    case PLAYER_THROW_RELEASE:
        player->actor.action_timer--;
        if (player->actor.action_timer > 0) {
            return;
        }

        throw_distance = measure_distance_and_check_barong_catch(entity->creature.facing, motion, animation,
                                                                 PLAYER_THROW_SCAN_TILES);
        if (throw_distance == 0) {
            player->actor.action_phase++;
            return;
        }
        player->carried_or_pushed_object->creature.state_flags |= ACTOR_THROW_ACTIVE;
        player->carried_or_pushed_object->creature.action_param = throw_distance;
        player->carried_or_pushed_object->creature.accuracy = 0x78;
        player->carried_or_pushed_object->creature.attack_bonus = 2;
        entity->creature.state_flags &= ~ACTOR_CARRYING;
        *(s32 *)&saved_held_item = *(s32 *)&held_item_record;
        CLEAR_ITEM_ENTRY(&held_item_record);
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        animation->frameTable = player_throw_release_direction_frames;
        set_sprite_animation_frame(animation,
                                   player_throw_release_direction_frames[VIEW_DIRECTION(entity->creature.facing)],
                                   PLAYER_THROW_RELEASE_FRAME, PLAYER_SPRITE_SLOT);
        player->actor.action_phase++;
        return;

    case PLAYER_THROW_LAND: {
        s32 next_entry;
        SpriteFrameState *next_anim;

        if (!(player->actor.action_work.player.input_flags & PLAYER_ON_GROUND)) {
            return;
        }
        motion->velocity_z.v = 0;
        next_anim = animation;
        if (entity->creature.state_flags & ACTOR_CARRYING) {
            player->actor.action_phase++;
            return;
        }
        next_anim->frameTable = player_throw_followup_frames;

        next_entry = VIEW_DIRECTION(entity->creature.facing);
        set_sprite_animation_frame(next_anim, player_throw_followup_frames[next_entry], 0, PLAYER_SPRITE_SLOT);
        player->actor.action_phase++;
        return;
    }

    case PLAYER_THROW_FINISH:
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return;
        }
        g_dungeon_status.flags |= TURN_PLAYER_ATTACK | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
        advance_party_turn_fractions(entity->creature.next_actor_header);
        advance_non_party_turn_fractions(entity->creature.next_actor_header);
        if (entity->creature.state_flags & ACTOR_CARRYING) {
            player->actor.action_callback.player_handler = handle_carrying_player_input;
            animation->frameTable = player_carry_frames;
        } else {
            player->actor.action_callback.player_handler = handle_player_input;
            animation->frameTable = player_wait_frames;
        }
        direction = VIEW_DIRECTION(entity->creature.facing);
        frames = animation->frameTable;
        set_sprite_animation_frame(animation, frames[direction], 0, PLAYER_SPRITE_SLOT);
        player->actor.action_phase++;
    }
}

/* Move to tile center over the remaining frames, then check for a ground item and resume carrying input if the
 * check returns positive. */
void update_alternate_tile_center_motion(PlayerRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite,
                                         ActorRecord *stats_actor) {
    if (g_dungeon_status.flags & TURN_FAST) {
        g_dungeon_status.movement_frames_left = 0;
    }
    if (g_dungeon_status.movement_frames_left != 0) {
        motion->velocity_x.v =
            ((tile_center(sprite->tile_x) << 16) - motion->x.v) / g_dungeon_status.movement_frames_left;
        motion->velocity_y.v =
            ((tile_center(sprite->tile_y) << 16) - motion->y.v) / g_dungeon_status.movement_frames_left;
    }
    if ((actor->actor.action_work.player.input_flags & PLAYER_WAKE_DUE) &&
        (g_dungeon_status.movement_frames_left == 6)) {
        begin_wake_sleepers_by_room_index(&actor->actor, motion, sprite, stats_actor);
        return;
    }
    if (!(actor->actor.action_work.player.input_flags & PLAYER_ON_GROUND)) {
        u8 *old_anim_table = sprite->frameTable;
        u8 *anim_table = player_alternate_motion_frames;
        if (old_anim_table != anim_table) {
            sprite->frameTable = anim_table;
            set_sprite_animation_frame(sprite, anim_table[VIEW_DIRECTION(stats_actor->creature.facing)], 0,
                                       PLAYER_SPRITE_SLOT);
        }
    }
    g_dungeon_status.movement_frames_left--;
    if (g_dungeon_status.movement_frames_left <= 0) {
        g_dungeon_status.movement_frames_left = 0;
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (collect_ground_item(actor, motion, sprite, stats_actor) > 0) {
            actor->actor.action_callback.player_handler = handle_carrying_player_input;
        }
    }
}

/* Updates timed movement and directional animation, then selects the next handler. */
void update_carrying_player_step(PlayerRecord *entity_in, ObjectPosition *motion_in, SpriteFrameState *sprite_in,
                                 PlayerRecord *actor_in) {
    PlayerRecord *entity = entity_in;
    ObjectPosition *motion = motion_in;
    SpriteFrameState *sprite = sprite_in;
    PlayerRecord *actor = actor_in;
    s32 phase_or_velocity;
    u8 phase;
    u8 *anim_table;
    PlayerActionHandler next_handler;
    u8 *frames;
    u8 *landing_frames;

    phase = entity->actor.action_phase;
    switch (phase) {
    case PLAYER_HOP_BEGIN:
    case PLAYER_HOP_LOW_BEGIN:
    case PLAYER_HOP_HIGH_BEGIN:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }
        phase = entity->actor.action_phase;
        phase_or_velocity = PLAYER_HOP_LOW_BEGIN;
        if (phase == PLAYER_HOP_BEGIN) {
            phase_or_velocity = -0x100000;
        } else {
            if (phase != phase_or_velocity) {
                phase_or_velocity = -0x140000;
            } else {
                phase_or_velocity = -0x80000;
            }
        }
        motion->velocity_z.v = phase_or_velocity;
        if (actor->actor.creature.state_flags & ACTOR_CARRYING) {
            anim_table = player_carry_jump_direction_frames;
        } else {
            anim_table = player_height_step_frames;
        }
        sprite->frameTable = anim_table;
        advance_party_turn_fractions(actor->actor.creature.next_actor_header);
        advance_non_party_turn_fractions(actor->actor.creature.next_actor_header);
        g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
        entity->actor.action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        frames = sprite->frameTable;
        set_sprite_animation_frame(sprite, frames[VIEW_DIRECTION(actor->actor.creature.facing)], 0, PLAYER_SPRITE_SLOT);
        entity->actor.action_phase++;
        return;
    case PLAYER_HOP_MOVE:
    case PLAYER_HOP_LOW_MOVE:
    case PLAYER_HOP_HIGH_MOVE:
        if (g_dungeon_status.movement_frames_left != 0) {
            motion->velocity_x.v =
                (distance_to_tile_center(sprite->tile_x, motion->x.w.i) << 16) / g_dungeon_status.movement_frames_left;
            motion->velocity_y.v =
                (distance_to_tile_center(sprite->tile_y, motion->y.w.i) << 16) / g_dungeon_status.movement_frames_left;
        }
        g_dungeon_status.movement_frames_left--;
        if (g_dungeon_status.movement_frames_left > 0) {
            return;
        }
        g_dungeon_status.movement_frames_left = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (actor->actor.creature.state_flags & ACTOR_CARRYING) {
            if (collect_ground_item(entity, motion, sprite, &actor->actor) <= 0) {
                return;
            }
            next_handler = handle_carrying_player_input;
            entity->actor.action_callback.player_handler = next_handler;
            return;
        }
        if (entity->actor.action_phase < PLAYER_HOP_HIGH_BEGIN) {
            if (collect_ground_item(entity, motion, sprite, &actor->actor) <= 0) {
                return;
            }
            next_handler = handle_player_input;
            entity->actor.action_callback.player_handler = next_handler;
            return;
        }
        sprite->frameTable = player_landing_direction_frames;
        landing_frames = sprite->frameTable;
        set_sprite_animation_frame(sprite, landing_frames[VIEW_DIRECTION(actor->actor.creature.facing)], 0,
                                   PLAYER_SPRITE_SLOT);
        g_dungeon_status.movement_frames_left = 1;
        entity->actor.action_phase++;
        return;
    case PLAYER_HOP_HIGH_LAND:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }
        g_dungeon_status.movement_frames_left = 0;
        if (collect_ground_item(entity, motion, sprite, &actor->actor) <= 0) {
            return;
        }
        next_handler = handle_player_input;
        entity->actor.action_callback.player_handler = next_handler;
        return;
    }
}

/* Resets the player's sleep action state and installs the directional sleep animation. */
void begin_player_sleep_action(PlayerRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                               ActorRecord *entity) {
    ActorRecord *actor = &body->actor;
    /* The shared data pointer is kept in the local sleep_frames to match the original. */
    u8 *sleep_frames;
    s32 paralysis_mask;

    actor->action_id = ACTOR_STATE_ASLEEP;
    actor->action_phase = PLAYER_SLEEP_BEGIN;
    actor->action_callback.handler = NULL;
    actor->action_timer = 0;
    clear_player_linked_action_flags();
    paralysis_mask = ~ACTOR_PARALYZED;
    /* paralysis_mask is set before sleep_frames is loaded because the original does it in this order. */
    sleep_frames = player_sleep_direction_frames;
    entity->creature.state_flags &= paralysis_mask;
    sprite->frameTable = sleep_frames;
    set_sprite_animation_frame(sprite, sleep_frames[VIEW_DIRECTION(entity->creature.facing)], 0, PLAYER_SPRITE_SLOT);
}

/* Runs the player's sleep: breathing sounds and passed turns until the sleep status ends, then the waking frames,
 * after which control returns. */
void update_player_sleep_action(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    s32 breath_sound;
    GameWork *scene = &g_game_work;

    (void)unused_position;
    switch (body->action_phase) {
    case PLAYER_SLEEP_BEGIN:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            sprite->frameTable = player_sleep_frames;
            set_sprite_animation_frame(sprite,
                                       player_sleep_frames[NEAREST_DIRECTION(
                                           scene->view.camera_rotation.parts.viewAngle + actor->creature.facing)],
                                       0, PLAYER_SPRITE_SLOT);
            body->action_callback.player_handler = handle_sleeping_player_input;
            body->action_phase++;
        }
        break;

    case PLAYER_SLEEP_WAIT:
        if (!(body->action_timer & 0x1F)) {
            breath_sound = AUDIO_SLEEP_BREATH_2;
            if (body->action_timer & 0x20) {
                breath_sound = AUDIO_SLEEP_BREATH_1;
            }
            play_sound_if_enabled(breath_sound);
        }
        if (!(g_dungeon_status.flags & TURN_INPUT_HELD) && (body->action_work.player.input_flags & PLAYER_ON_GROUND)) {
            if ((scene->controller.held & PAD_CIRCLE) && (check_fast_turn_allowed() != 0)) {
                g_dungeon_status.flags |= TURN_FAST;
            }
            if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) == 0) {
                sprite->frameTable = return_magic_frames;
                set_sprite_animation_frame(sprite, return_magic_frames[VIEW_DIRECTION(actor->creature.facing)],
                                           0, PLAYER_SPRITE_SLOT);
                body->action_callback.handler = NULL;
                g_dungeon_status.activity_counts.parts.pending_action_count += 1;
                body->action_phase += 1;
            } else {
                advance_party_turn_fractions(actor->creature.next_actor_header);
                advance_non_party_turn_fractions(actor->creature.next_actor_header);
                g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
            }
        }
        break;

    case PLAYER_SLEEP_WAKE:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            actor->creature.state_flags &= ~ACTOR_ASLEEP;
            advance_party_turn_fractions(actor->creature.next_actor_header);
            advance_non_party_turn_fractions(actor->creature.next_actor_header);
            g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
            body->action_callback.player_handler = handle_player_input;
            g_dungeon_status.activity_counts.parts.pending_action_count -= 1;
        }
        break;
    }

    body->action_timer += 1;
}

/* Updates a spinning movement sequence and restores the actor's original rotation. */
void update_player_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    switch (body->action_phase) {
    case ACTOR_RANDOM_WARP_BEGIN:
        actor->creature.movement_facing = actor->creature.facing & ANGLE_MASK;
        actor->creature.state_flags &= ~ACTOR_UNAVAILABLE;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_RANDOM_WARP_RISE:
        actor->creature.facing += ANGLE_STEP;
        position->velocity_z.v += WORLD_UNITS(-1);
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        actor->creature.ground_height = sample_terrain_surface_height(
            position->x.w.i, position->y.w.i, (view_outline_snap_pending = 1, TERRAIN_FROM_TOP));
        body->height_offset.w.i = -512;
        body->action_timer = 16;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        body->action_phase++;
        return;
    case ACTOR_RANDOM_WARP_FALL:
        actor->creature.facing += ANGLE_STEP;
        if (body->action_work.player.input_flags & PLAYER_ON_GROUND) {
            body->action_timer = 32;
            body->action_phase++;
        }
        return;
    case ACTOR_RANDOM_WARP_TURN_BACK:
        actor->creature.facing += ANGLE_STEP;
        if ((actor->creature.facing & ANGLE_MASK) != (actor->creature.movement_facing & ANGLE_MASK)) {
            return;
        }
        set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y,
                                         (actor->creature.state_flags & ACTOR_PLAYER_SIDE)
                                             ? TILE_PLAYER_SIDE_COUNT_MASK
                                             : TILE_OTHER_SIDE_COUNT_MASK);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->creature.facing = actor->creature.movement_facing;
        actor->creature.state_flags &=
            ~ACTOR_UNAVAILABLE;
        restore_player_control_callback(body, actor);

        return;
    default:
        return;
    }
}

/* The pad octant precedes subtraction of direction_offset and conversion to heading units. */
enum InputOctant {
    INPUT_OCTANT_RIGHT = 0, /* Use the direction for right before compensating for the view */
    INPUT_OCTANT_DOWN_RIGHT = 1, /* Use the direction for down and right before compensating for the view */
    INPUT_OCTANT_DOWN = 2, /* Use the direction for down before compensating for the view */
    INPUT_OCTANT_DOWN_LEFT = 3, /* Use the direction for down and left before compensating for the view */
    INPUT_OCTANT_LEFT = 4, /* Use the direction for left before compensating for the view */
    INPUT_OCTANT_UP_LEFT = 5, /* Use the direction for up and left before compensating for the view */
    INPUT_OCTANT_UP = 6, /* Use the direction for up before compensating for the view */
    INPUT_OCTANT_UP_RIGHT = 7, /* Use the direction for up and right before compensating for the view */
};

/* input_angle in resolve_player_input_facing holds a heading or an unset marker before masking. */
#define INPUT_FACING_UNSET (-1) /* Skip stepped turning until the pad supplies a direction */

/* Converts directional input to an angle, optionally stepping from the current angle, and updates
 * input_flags. */
u16 resolve_player_input_facing(s16 direction_offset, s16 *input_flags, s16 *angle) {
    u32 input = (u16)g_game_work.controller.held;
    s32 directions;
    s16 input_angle = INPUT_FACING_UNSET;

    directions = input & PAD_DIRECTIONS;
    if (!(input & PAD_TRIANGLE)) {
        *input_flags &= ~PAD_DIRECTIONS;
    }
    switch (input >> 12) {
    case PAD_RIGHT >> 12:
        if (!((u16)*input_flags & directions)) {
            s32 offset = direction_offset;

            input_angle = (INPUT_OCTANT_RIGHT - offset) << DIRECTION_SHIFT;
        }
        break;
    case (PAD_RIGHT | PAD_DOWN) >> 12: {
        s32 offset = direction_offset;

        input_angle = (INPUT_OCTANT_DOWN_RIGHT - offset) << DIRECTION_SHIFT;
        *input_flags = (*input_flags & ~PAD_DIRECTIONS) | directions;
        break;
    }
    case PAD_DOWN >> 12:
        if (!((u16)*input_flags & directions)) {
            s32 offset = direction_offset;

            input_angle = (INPUT_OCTANT_DOWN - offset) << DIRECTION_SHIFT;
        }
        break;
    case (PAD_DOWN | PAD_LEFT) >> 12: {
        s32 offset = direction_offset;

        input_angle = (INPUT_OCTANT_DOWN_LEFT - offset) << DIRECTION_SHIFT;
        *input_flags = (*input_flags & ~PAD_DIRECTIONS) | directions;
        break;
    }
    case PAD_LEFT >> 12:
        if (!((u16)*input_flags & directions)) {
            s32 offset = direction_offset;

            input_angle = (INPUT_OCTANT_LEFT - offset) << DIRECTION_SHIFT;
        }
        break;
    case (PAD_LEFT | PAD_UP) >> 12: {
        s32 offset = direction_offset;

        input_angle = (INPUT_OCTANT_UP_LEFT - offset) << DIRECTION_SHIFT;
        *input_flags = (*input_flags & ~PAD_DIRECTIONS) | directions;
        break;
    }
    case PAD_UP >> 12:
        if (!((u16)*input_flags & directions)) {
            s32 offset = direction_offset;

            input_angle = (INPUT_OCTANT_UP - offset) << DIRECTION_SHIFT;
        }
        break;
    case (PAD_UP | PAD_RIGHT) >> 12: {
        s32 offset = direction_offset;

        input_angle = (INPUT_OCTANT_UP_RIGHT - offset) << DIRECTION_SHIFT;
        *input_flags = (*input_flags & ~PAD_DIRECTIONS) | directions;
        break;
    }
    default:
        *input_flags &= ~PAD_DIRECTIONS;
        break;
    }
    *input_flags &= ~PLAYER_TURNING;
    if (angle != NULL && input_angle != INPUT_FACING_UNSET) {
        *angle = *angle & ANGLE_HALF_TURN ? *angle | FACING_SIGN_BITS : *angle & (ANGLE_HALF_TURN - 1);
        input_angle = input_angle & ANGLE_HALF_TURN ? input_angle | FACING_SIGN_BITS
                                                    : input_angle & (ANGLE_HALF_TURN - 1);
        if (__builtin_abs(*angle - input_angle) > ANGLE_HALF_TURN) {
            input_angle = (*angle & ~ANGLE_MASK) | (input_angle & ANGLE_MASK);
        }
        if (*angle < input_angle) {
            input_angle = *angle + ANGLE_STEP;
            *input_flags |= PLAYER_TURNING;
        } else if (input_angle < *angle) {
            input_angle = *angle - ANGLE_STEP;
            *input_flags |= PLAYER_TURNING;
        }
    }
    return input_angle & ANGLE_MASK;
}
