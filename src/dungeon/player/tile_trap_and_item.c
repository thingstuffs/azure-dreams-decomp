#include "common.h"
#include "shared/action_log_codes.h"
#include "shared/dungeon_floor.h"
#include "shared/dungeon_item_entries.h"
#include "shared/entity.h"
#include "shared/game_state.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "shared/item_ids.h"
#include "shared/monster_ids.h"
#include "shared/pad_state.h"
#include "shared/sprite_frame_state.h"
#include "engine/item.h"
#include "dungeon/actor/effect.h"
#include "dungeon/effect.h"
#include "dungeon/item.h"
#include "dungeon/item/message.h"
#include "dungeon/level.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/tile_flags.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/player.h"
#include "dungeon/player/held_item_kind_data.h"
#include "dungeon/player/item.h"
#include "dungeon/player/position.h"
#include "dungeon/system.h"

/* What lies on the player's tile: the hidden trap and the ground item.
 *
 * Inferred to be one original file, not proven: the routines stand side by side on the disc, and those that others
 * call are called only from near by. */

/* Sample the tile and use its height for the entry lookup before restoring the actor height. */
s16 check_tile_entry_at_adjusted_height(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite,
                                        ActorRecord *actor) {
    s16 result;
    u16 saved_ground_height;

    saved_ground_height = actor->creature.ground_height;
    actor->creature.ground_height = sample_terrain_surface_height(
        tile_center(sprite->tile_x), tile_center(sprite->tile_y), saved_ground_height - HEIGHT_STEP);
    result = find_flagged_tile_entry(player, motion, sprite, actor);
    actor->creature.ground_height = saved_ground_height;
    return result;
}

/* Picks up the item under the player, or only names it. With no item but a pending trap it starts the trap and
 * returns 0; otherwise it returns 1. */
s16 collect_ground_item(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite,
                        ActorRecord *stats_actor) {
    GameWork *game_work;
    s16 ground_index;
    char *text_cursor;
    void *message_start;
    s32 free_list_index;
    s32 free_item_index;
    s16 item_index;
    s16 list_index;
    s32 gold_amount;
    DungeonItemEntry *ground_item;
    DungeonItemEntry *named_item;
    DungeonItemEntry *special_item;
    DungeonItemEntry *floor_source;
    DungeonItemEntry *consumed_item;
    DungeonItemEntry *inventory_slot;
    ActionLogEntry *log_entry;
    s32 consumed_index;
    s16 pickup_index;
    DungeonItemEntry *pickup_slot;
    DungeonItemEntry *ground_items;
    DungeonItemEntry *special_floor_base;
    DungeonItemEntry *pickup_floor_base;
    s32 item_kind;

    game_work = &g_game_work;
    ground_index =
        find_floor_item_at_tile_and_height(sprite->tile_x, sprite->tile_y, stats_actor->creature.ground_height);
    if (ground_index < 0) {
        if (player->trap_index < 0) {
            return 1;
        }
        begin_player_trap_trigger(player, position, sprite, stats_actor);
        return 0;
    }
    message_start = get_unused_text_buffer();
    text_cursor = write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, message_start);
    if (held_item_record.kind != ITEM_KIND_NONE) {
        clear_byte_and_advance(expand_text_control_codes(
            dungeon_ground_item_underfoot_message_suffix,
            append_item_name_with_value(
                &dungeon_ground_items[ground_index],
                expand_text_control_codes(dungeon_ground_item_you_are_on_first_lead_message, text_cursor))));
        display_text_with_fullwidth_adjustment(message_start);
        return 1;
    }
    free_item_index = find_last_free_item_run_start();
    free_list_index = find_free_item_slot_and_end_list();
    if ((GAME_STATE->log.head.flags & LOG_PLAYBACK) == 0) {
        if ((game_work->controller.held & PAD_CIRCLE) != 0) {
            append_packed_action_record(stats_actor, LOG_ACTION_LEAVE_ITEM, 0, 0);
            clear_byte_and_advance(expand_text_control_codes(
                dungeon_ground_item_underfoot_message_suffix,
                append_item_name_with_value(
                    &dungeon_ground_items[ground_index],
                    expand_text_control_codes(dungeon_ground_item_you_are_on_second_lead_message, text_cursor))));
            display_text_with_fullwidth_adjustment(message_start);
            return 1;
        }
    } else {
        log_entry = read_next_action_log_entry();
        if (log_entry != NULL) {
            if ((log_entry->action & LOG_ACTION_CODE_MASK) == LOG_ACTION_LEAVE_ITEM) {
                return 1;
            }
            step_back_action_log();
        }
    }
    ground_items = dungeon_ground_items;
    ground_item = &ground_items[ground_index];
    if ((ground_item->kind == ITEM_KIND_COIN) ||
        ((ground_item->kind == ITEM_KIND_GOODS) && (ground_item->subtype == ITEM_BLUE_COLLAR)) ||
        ((ground_item->kind == ITEM_KIND_EGG) && (ground_item->subtype == MONSTER_HIKEWNE))) {
        named_item = &dungeon_ground_items[ground_index];
        text_cursor = append_item_name_with_value(named_item, text_cursor);
        if (named_item->kind == ITEM_KIND_COIN) {
            text_cursor = expand_text_control_codes(dungeon_ground_item_collect_obtained_tail_message, text_cursor);
        } else {
            text_cursor = expand_text_control_codes(dungeon_ground_item_obtained_first_tail_message, text_cursor);
        }
        special_floor_base = dungeon_ground_items;
        player->actor.action_work.player.input_flags |= PLAYER_PICKUP_DUE;
        special_item = &special_floor_base[ground_index];
        item_kind = special_item->kind;
        if (item_kind == ITEM_KIND_GOODS) {
            text_cursor = expand_text_control_codes(
                dungeon_ground_item_two_familiars_second_line_message,
                write_text_byte_and_advance(
                    SCRIPT_OP_NEW_LINE,
                    expand_text_control_codes(dungeon_ground_item_two_familiars_first_line_message,
                                              write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text_cursor))));
            player->familiar_slot_state[COLLAR_SLOT_BLUE] = COLLAR_AVAILABLE;
            if (GAME_STATE->familiar_direction[COLLAR_SLOT_RED] != 3) {
                GAME_STATE->familiar_direction[COLLAR_SLOT_BLUE] = 3;
            } else {
                GAME_STATE->familiar_direction[COLLAR_SLOT_BLUE] = 5;
            }
            GAME_STATE->familiar_ai_mode[COLLAR_SLOT_BLUE] = FAMILIAR_USES_ALL;
        } else if (item_kind == ITEM_KIND_COIN) {
            gold_amount = get_coin_value(special_item);
            player->dungeon_money += gold_amount;
            create_actor_value_popup(POPUP_GOLD | POPUP_PALETTE_GOLD, stats_actor, gold_amount, POPUP_SHRINK_OUT);
        }
        consumed_index = ground_index;
        pickup_slot = &GAME_STATE->pickup_item;
        pickup_floor_base = dungeon_ground_items;
        consumed_item = &pickup_floor_base[consumed_index];
        /* BYTES: Copy the four item bytes with a single word transfer. */
        *(u32 *)pickup_slot = *(u32 *)consumed_item;
        consumed_item->subtype = 0;
        consumed_item->kind = ITEM_KIND_NONE;
        update_map_cell_flags_with_item_limit(dungeon_ground_item_positions[consumed_index].x,
                                              dungeon_ground_item_positions[consumed_index].y, TILE_HAS_ITEM);
        player->action_item = pickup_slot;
    } else {
        item_index = free_item_index;
        list_index = free_list_index;
        if ((item_index < 0) || (list_index < 0)) {
            text_cursor = expand_text_control_codes(
                dungeon_ground_item_underfoot_message_suffix,
                append_item_name_with_value(
                    &dungeon_ground_items[ground_index],
                    expand_text_control_codes(
                        dungeon_ground_item_you_are_on_third_lead_message,
                        write_text_byte_and_advance(
                            SCRIPT_OP_NEW_LINE,
                            expand_text_control_codes(dungeon_ground_item_bag_full_message, text_cursor)))));
        } else {
            pickup_index = ground_index;
            floor_source = &dungeon_ground_items[pickup_index];
            text_cursor = expand_text_control_codes(dungeon_ground_item_obtained_second_tail_message,
                                                    append_item_name_with_value(floor_source, text_cursor));
            inventory_slot = &GAME_STATE->items[item_index];
            /* BYTES: Copy the four item bytes with a single word transfer. */
            *(u32 *)inventory_slot = *(u32 *)floor_source;
            GAME_STATE->item_list[list_index] = inventory_slot;
            player->actor.action_work.player.input_flags |= PLAYER_PICKUP_DUE;
            floor_source->subtype = 0;
            floor_source->kind = ITEM_KIND_NONE;
            update_map_cell_flags_with_item_limit(dungeon_ground_item_positions[pickup_index].x,
                                                  dungeon_ground_item_positions[pickup_index].y, TILE_HAS_ITEM);
            player->action_item = inventory_slot;
        }
    }
    clear_byte_and_advance(text_cursor);
    display_text_with_fullwidth_adjustment(message_start);
    return 1;
}

/* Note in trap_index the hidden trap at the player's tile and return 0; if there is none, return 1 and leave
 * trap_index negative. */
s16 find_flagged_tile_entry(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite,
                            ActorRecord *actor) {
    s16 entry_index;
    s32 failed;

    entry_index = find_floor_object_at_tile_and_height(
        sprite->tile_x,
        sprite->tile_y,
        actor->creature.ground_height);
    player->trap_index = entry_index;

    if (entry_index < 0) {
        failed = 1;
    } else {
        if (floor_objects[entry_index].flags & TRAP_HIDDEN) {
            failed = 0;
        } else {
            player->trap_index = -1;
            failed = 1;
        }
    }
    return failed;
}
