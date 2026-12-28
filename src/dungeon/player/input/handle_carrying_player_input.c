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
#include "sdk/abs.h"

/* Handles commands while carrying an object, including movement, menus, familiar actions, putting it
   down, and throwing. */
void handle_carrying_player_input(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity) {
    GameWork *held_D_80083160 = &g_game_work;
    s16 new_facing;
    s16 value; /* the pending HP change, then the familiar slot of a recorded command */
    s32 code;
    s32 flags14;
    s32 flags1C;
    u16 input_flags;
    u32 slot;
    u8 data_50;
    u8 data_78;
    u8 data_80;
    u8 data_90;
    u8 data_70;
    PlayerRecord *move_state;
    SpriteFrameState *call_arg;
    ActionLogEntry *record;
    DungeonItemEntry *looked_up;
    DungeonItemEntry *fourth;

    if (player->actor.action_id != ACTOR_STATE_NO_OP) {
        if (player->actor.action_work.player.input_flags & PLAYER_WAKE_DUE) {
            begin_wake_nearby_monsters(&player->actor, motion, sprite, entity);
            return;
        }
    }
    player->actor.action_id = ACTOR_STATE_NO_OP;
    if (!(entity->creature.property_flags & ACTOR_MOTION_HELD)) {
        select_floor_entry_under_player(sprite, entity);
        motion->velocity_x.v = motion->velocity_y.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
    }
    sprite->flags &= ~SPRITE_ANIM_PAUSED;
    player->actor.action_phase = 0;
    g_dungeon_status.flags &= ~TURN_FAST;
    value = entity->creature.hp_delta;
    if ((value < 0) || (player->damage_reaction_flags & PLAYER_DAMAGE_REACTION_DUE)) {
        begin_player_damage_reaction(player, motion, sprite, entity);
        return;
    }
    if (value > 0) {
        apply_pending_byte_increase(&player->actor, motion, sprite, entity);
    }
    flags14 = entity->creature.property_flags;
    if (flags14 & ACTOR_ATTACK_DODGED) {
        entity->creature.property_flags = flags14 & ~ACTOR_ATTACK_DODGED;
    }
    if (!(player->actor.action_work.player.input_flags & PLAYER_ON_GROUND)) {
        begin_player_landing(&player->actor, motion, sprite, entity);
        return;
    }
    flags1C = entity->creature.state_flags;
    if (flags1C & ACTOR_ASLEEP) {
        begin_player_sleep_action(&player->actor, motion, sprite, entity);
        return;
    }
    if (!(flags1C & ACTOR_CARRYING)) {
        PlayerActionHandler callback;
        u8 *table;

        call_arg = sprite;
        callback = handle_player_input;
        table = player_wait_frames;
        player->actor.action_callback.player_handler = callback;
        call_arg->frameTable = table;
        set_sprite_animation_frame(call_arg,
            table[VIEW_DIRECTION(entity->creature.facing)], 0, 1);
        return;
    }
    if ((player->carried_or_pushed_object != 0) && ((can_entity_gain_level(entity) == 0)
        || (begin_selected_target_level_up(&player->actor, motion, sprite, entity) == 0))) {
        if (!(g_dungeon_status.flags & TURN_INPUT_HELD)) {
            if (entity->creature.state_flags & ACTOR_PARALYZED) {
                if (!(GAME_STATE->log.head.flags & LOG_PLAYBACK) && (held_D_80083160->buttons & PAD_SQUARE)) {
                    entity->creature.action_param = 2;
                    dungeon_menu_action_state.argument = 2;
                    begin_player_menu_action(&player->actor, motion, sprite, &create_animated_selection_menu_owner);
                    selected_item_record_alias.subject.item = NULL;
                    {

                        player->wait_object = 0;
                        player->selected_familiar = NULL;
                    }
                    return;
                }
                begin_player_wait_turn(&player->actor, motion, sprite, entity);
                return;
            }
            if (GAME_STATE->log.head.flags & LOG_PLAYBACK) {
                input_flags = player->actor.action_work.player.input_flags;
                player->actor.action_work.player.input_flags = input_flags & ~PLAYER_LANDING_DUE;
                if (input_flags & PLAYER_ON_MENU_TILE) {
                    player->actor.action_work.player.input_flags = input_flags & ~(PLAYER_LANDING_DUE | PLAYER_ON_MENU_TILE);
                }
                record = read_next_action_log_entry();
                if (record != NULL) {
                    new_facing = (record->action & 7) << 9;
                    entity->creature.facing &= ANGLE_MASK;
                    if (entity->creature.facing != new_facing) {
                        entity->creature.facing = entity->creature.facing & 0x800 ? entity->creature.facing | 0xF800 : entity->creature.facing & 0x7FF;
                        new_facing = new_facing & 0x800 ? new_facing | 0xF800 : new_facing & 0x7FF;
                        if (abs(entity->creature.facing - new_facing) > ANGLE_HALF_TURN) {
                            entity->creature.facing = (new_facing & ~ANGLE_MASK) | (entity->creature.facing & ANGLE_MASK);
                        }
                        if (new_facing < entity->creature.facing) {
                            entity->creature.facing -= ANGLE_STEP;
                        } else {
                            entity->creature.facing += ANGLE_STEP;
                        }
                        step_back_action_log();
                        call_arg = sprite;
                        call_arg->frameTable = player_carry_frames;
                        set_sprite_animation_frame(call_arg,
                            player_carry_frames[VIEW_DIRECTION(entity->creature.facing)], 0, 1);
                        return;
                    }
                    active_actor_command_code = record->action & LOG_ACTION_CODE_MASK;
                    code = active_actor_command_code;
                    switch (code) {
                    case LOG_ACTION_WAIT:
                        begin_player_wait_turn(&player->actor, motion, sprite, entity);
                        return;
                    case LOG_ACTION_USE_ITEM:
                        if (dispatch_selected_item_use(player, record->payload & LOG_VALUE_MASK,
                            record[1].payload & LOG_VALUE_MASK) >= 0) {
                            advance_action_log_cursor();
                            return;
                        }
                        step_back_action_log();
                        return;
                    case LOG_ACTION_USE_ON_FAMILIAR:
                        data_50 = record->payload;
                        value = (data_50 & LOG_FAMILIAR_MASK) >> LOG_FAMILIAR_SHIFT;
                        looked_up = select_item_record_pointer(data_50 & LOG_VALUE_MASK);
                        if (dispatch_dungeon_category_action(player->actor.tail.player.familiars[value], looked_up, 0x15,
                            0) < 0) {
                            step_back_action_log();
                            return;
                        }
                        return;
                    case LOG_ACTION_FAMILIAR_CALL:
                        looked_up = select_item_record_pointer(record->payload & LOG_VALUE_MASK);
                        slot = record->payload;
                        slot &= LOG_FAMILIAR_MASK;
                        slot >>= LOG_FAMILIAR_SHIFT;
                        request_familiar_deployment_change(player, motion, sprite, looked_up, slot);
                        return;
                    case LOG_ACTION_FAMILIAR_RETURN:
                        slot = record->payload;
                        slot &= LOG_FAMILIAR_MASK;
                        slot >>= LOG_FAMILIAR_SHIFT;
                        fourth = player->familiar_items[slot];
                        request_familiar_deployment_change(player, motion, sprite, fourth, slot);
                        return;
                    case LOG_ACTION_FAMILIAR_FACING:
                        data_70 = record->payload;
                        set_linked_actor_octant_facing((data_70 & LOG_FAMILIAR_MASK) >> LOG_FAMILIAR_SHIFT, data_70 & LOG_DIRECTION_MASK);
                        return;
                    case LOG_ACTION_FAMILIAR_BEHAVIOR:
                        data_78 = record->payload;
                        set_familiar_ai_mode((data_78 & LOG_FAMILIAR_MASK) >> LOG_FAMILIAR_SHIFT, data_78 & LOG_VALUE_MASK);
                        return;
                    case LOG_ACTION_FAMILIAR_ACTION:
                        data_80 = record->payload;
                        set_linked_actor_pending_value((data_80 & LOG_FAMILIAR_MASK) >> LOG_FAMILIAR_SHIFT, data_80 & LOG_VALUE_MASK);
                        return;
                    case LOG_ACTION_FAMILIAR_FORMATION:
                        data_90 = record->payload;
                        set_familiar_formation_offset((data_90 & LOG_FAMILIAR_MASK) >> LOG_FAMILIAR_SHIFT, data_90 & LOG_DIRECTION_MASK);
                        return;
                    case LOG_ACTION_SUMMON:
                        looked_up = select_item_record_pointer(record->payload & LOG_VALUE_MASK);
                        if (looked_up->flags & ITEM_IN_USE) {
                            try_begin_familiar_removal(&player->actor, motion, sprite, looked_up);
                            return;
                        }
                        begin_familiar_summoning(player, motion, sprite, looked_up);
                        return;
                    case LOG_ACTION_TARGETED_ACTION:
                        begin_player_familiar_fusion(&player->actor, motion, sprite, entity);
                        return;
                    case LOG_ACTION_CALL_HANDLER:
                        actor_command_handlers[record->payload & LOG_SCRIPT_VALUE_MASK]();
                        return;
                    case LOG_ACTION_MOVE:
                        move_state = player;
                        try_move_carrying_player(move_state, motion, sprite, entity);
                        return;
                    case LOG_ACTION_PUT_DOWN:
                        try_begin_put_down_carried_object(&player->actor, motion, sprite, entity);
                        return;
                    case LOG_ACTION_JUMP_OR_THROW:
                        player->actor.action_timer = 6;
                        begin_throw_carried_object(&player->actor, motion, sprite, entity);
                        return;
                    default:
                        return;
                    }
                }
            } else {
                s32 flag_200;

                flag_200 = player->actor.action_work.player.input_flags & PLAYER_ON_MENU_TILE;
                active_actor_command_code = 0;
                if (flag_200 && (has_pending_actor_or_turn_action(entity) == 0) && !(g_dungeon_status.flags & TURN_INPUT_HELD)) {
                    player->actor.action_work.player.input_flags &= ~PLAYER_ON_MENU_TILE;
                    if (get_floor_marker_kind_at_tile(sprite->tile_x, sprite->tile_y)
                        != 0) {
                        begin_player_menu_action(&player->actor, motion, sprite, create_cached_elevator_notice);
                        return;
                        return;
                    }
                }
                if (held_D_80083160->buttons & PAD_SQUARE) {
                    begin_player_menu_action(&player->actor, motion, sprite, &create_selection_menu_with_saved_value);
                    return;
                }
                if ((held_D_80083160->buttons & PAD_TRIANGLE) || !(held_D_80083160->buttons & (PAD_L2 | PAD_R2))
                    || (begin_familiar_command_selection(player, motion, sprite, ((held_D_80083160->buttons >> 1) ^ 1) & 1, 0)
                    == 0)) {

                    new_facing = resolve_player_input_facing(player->actor.action_count, &player->actor.action_work.player.input_flags,
                        &entity->creature.facing);
                    if (new_facing != 0xFFF) {
                        entity->creature.facing = new_facing;
                        if (!(held_D_80083160->buttons & PAD_TRIANGLE)) {
                            if (!(player->actor.action_work.player.input_flags & PLAYER_TURNING)) {
                                player->actor.action_work.player.input_flags &= ~PLAYER_LANDING_DUE;
                                if (entity->creature.state_flags & ACTOR_CONFUSED) {
                                    entity->creature.facing =
                                        (entity->creature.facing + (generate_random_value() & 0xE00));
                                }
                                move_state = player;
                                try_move_carrying_player(move_state, motion, sprite, entity);
                                return;
                            }
                        }
                    }
                    if ((held_D_80083160->buttons & (PAD_TRIANGLE | PAD_CIRCLE)) == 0x30) {
                        player->actor.action_work.player.input_flags &= ~PLAYER_LANDING_DUE;
                        begin_player_wait_turn(&player->actor, motion, sprite, entity);
                        return;
                    }

                    if (player->actor.action_work.player.input_flags & PLAYER_CROSS_HELD) {
                        if (!(held_D_80083160->buttons & PAD_CROSS)) {
                            player->actor.action_work.player.input_flags &= ~PLAYER_CROSS_HELD;
                        }
                    } else if (held_D_80083160->buttons & PAD_CROSS) {
                        if (!(held_D_80083160->buttons & PAD_CIRCLE)) {
                            try_begin_put_down_carried_object(&player->actor, motion, sprite, entity);
                            return;
                        }
                        player->actor.action_timer = 6;
                        begin_throw_carried_object(&player->actor, motion, sprite, entity);
                        return;
                    }
                    call_arg = sprite;
                    call_arg->frameTable = player_carry_frames;
                    set_sprite_animation_frame(call_arg,
                        player_carry_frames[VIEW_DIRECTION(entity->creature.facing)], 0, 1);
                }
            }
        } else {
            call_arg = sprite;
            call_arg->frameTable = player_carry_frames;
            set_sprite_animation_frame(call_arg,
                player_carry_frames[VIEW_DIRECTION(entity->creature.facing)], 0, 1);
        }
    }
}
