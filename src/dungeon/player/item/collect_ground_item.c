#include "dungeon/player/held_item_kind_data.h"
#include "shared/game_state.h"
#include "shared/monster_ids.h"
#include "dungeon/level/tile_flags.h"
#include "shared/dungeon_item_entries.h"
#include "shared/item_ids.h"
#include "shared/sprite_frame_state.h"
#include "common.h"

#include "shared/game_work.h"
#include "dungeon/player.h"
#include "dungeon/effect.h"
#include "dungeon/actor/effect.h"
#include "dungeon/player/item.h"
#include "dungeon/system.h"
#include "dungeon/item/message.h"


#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"

#include "dungeon/item.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "engine/item.h"
#include "shared/pad_state.h"
#include "shared/action_log_codes.h"

/* Picks up the item under the player, or only names it. With no item but a pending trap it starts the trap and
 * returns 0; otherwise it returns 1. */
s16 collect_ground_item(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *stats_actor) {
    GameWork *sys;
    s16 ground_index;
    char *message;
    void *message_handle;
    s32 free_entry;
    s32 free_slot;
    s16 slot_index;
    s16 entry_index;
    s32 pickup_value;
    DungeonItemEntry *ground_item;
    DungeonItemEntry *named_item;
    DungeonItemEntry *special_item;
    DungeonItemEntry *stored_item;
    DungeonItemEntry *consumed_item;
    DungeonItemEntry *inventory_slot;
    ActionLogEntry *log_entry;
    s32 consumed_index;
    s16 stored_index;
    DungeonItemEntry *pickup_slot;
    DungeonItemEntry *ground_items;
    DungeonItemEntry *special_items;
    DungeonItemEntry *consumed_items;
    s32 item_kind;

    sys = &g_game_work;
    ground_index = find_floor_item_at_tile_and_height(sprite->tile_x, sprite->tile_y, stats_actor->creature.ground_height);
    if (ground_index < 0) {
        if (player->trap_index < 0) {
            return 1;
        }
        begin_player_trap_trigger(player, position, sprite, stats_actor);
        return 0;
    }
    message_handle = get_unused_text_buffer();
    message = write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, message_handle);
    if (held_item_kind_alias != 0) {
        clear_byte_and_advance(expand_text_control_codes(dungeon_ground_item_underfoot_message_suffix, append_item_name_with_value(&dungeon_ground_items[ground_index], expand_text_control_codes(dungeon_ground_item_you_are_on_first_lead_message,
            message))));
        display_text_with_fullwidth_adjustment(message_handle);
        return 1;
    }
    free_slot = find_last_zero_entry_run_start();
    free_entry = find_free_item_slot_and_end_list();
    if ((GAME_STATE->log.head.flags & LOG_PLAYBACK) == 0) {
        if ((sys->controller.held & PAD_CIRCLE) != 0) {
            append_packed_action_record(stats_actor, LOG_ACTION_LEAVE_ITEM, 0, 0);
            clear_byte_and_advance(expand_text_control_codes(dungeon_ground_item_underfoot_message_suffix, append_item_name_with_value(&dungeon_ground_items[ground_index], expand_text_control_codes(dungeon_ground_item_you_are_on_second_lead_message,
                message))));
            display_text_with_fullwidth_adjustment(message_handle);
            return 1;
        }
    } else {
        log_entry = read_next_action_log_entry();
        if (log_entry != 0) {
            if ((log_entry->action & LOG_ACTION_CODE_MASK) == LOG_ACTION_LEAVE_ITEM) {
                return 1;
            }
            step_back_action_log();
        }
    }
    ground_items = dungeon_ground_items;
    ground_item = &ground_items[ground_index];
    if ((ground_item->kind == ITEM_KIND_COIN) || ((ground_item->kind == ITEM_KIND_GOODS) && (ground_item->subtype == ITEM_BLUE_COLLAR))
        || ((ground_item->kind == ITEM_KIND_EGG) && (ground_item->subtype == MONSTER_HIKEWNE))) {
        named_item = &dungeon_ground_items[ground_index];
        message = append_item_name_with_value(named_item, message);
        if (named_item->kind == ITEM_KIND_COIN) {
            message = expand_text_control_codes(dungeon_ground_item_collect_obtained_tail_message, message);
        } else {
            message = expand_text_control_codes(dungeon_ground_item_obtained_first_tail_message, message);
        }
        special_items = dungeon_ground_items;
        player->actor.action_work.player.input_flags |= PLAYER_PICKUP_DUE;
        special_item = &special_items[ground_index];
        item_kind = special_item->kind;
        if (item_kind == ITEM_KIND_GOODS) {
            message = expand_text_control_codes(dungeon_ground_item_two_familiars_second_line_message, write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, expand_text_control_codes(dungeon_ground_item_two_familiars_first_line_message, write_text_byte_and_advance(SCRIPT_OP_NEW_LINE,
                message))));
            player->familiar_slot_state[1] = 1;
            if (GAME_STATE->familiar_direction[0] != 3) {
                GAME_STATE->familiar_direction[1] = 3;
            } else {
                GAME_STATE->familiar_direction[1] = 5;
            }
            GAME_STATE->familiar_ai_mode[1] = FAMILIAR_USES_ALL;
        } else if (item_kind == ITEM_KIND_COIN) {
            pickup_value = get_coin_value(special_item);
            player->dungeon_money += pickup_value;
            create_actor_value_popup(POPUP_GOLD | 7, stats_actor, pickup_value, 1);
        }
        consumed_index = ground_index;
        pickup_slot = &GAME_STATE->pickup_item;
        consumed_items = dungeon_ground_items;
        consumed_item = &consumed_items[consumed_index];
        /* BYTES: Copy the four item bytes with a single word transfer. */
        *(u32 *)pickup_slot = *(u32 *)consumed_item;
        consumed_item->subtype = 0;
        consumed_item->kind = ITEM_KIND_NONE;
        update_map_cell_flags_with_item_limit(dungeon_ground_item_positions[consumed_index].x, dungeon_ground_item_positions[consumed_index].y, TILE_HAS_ITEM);
        player->action_item = pickup_slot;
    } else {
        slot_index = free_slot;
        entry_index = free_entry;
        if ((slot_index < 0) || (entry_index < 0)) {
            message = expand_text_control_codes(dungeon_ground_item_underfoot_message_suffix, append_item_name_with_value(&dungeon_ground_items[ground_index], expand_text_control_codes(dungeon_ground_item_you_are_on_third_lead_message,
                write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, expand_text_control_codes(dungeon_ground_item_bag_full_message, message)))));
        } else {
            stored_index = ground_index;
            stored_item = &dungeon_ground_items[stored_index];
            message = expand_text_control_codes(dungeon_ground_item_obtained_second_tail_message, append_item_name_with_value(stored_item, message));
            inventory_slot = &GAME_STATE->items[slot_index];
            /* BYTES: Copy the four item bytes with a single word transfer. */
            *(u32 *)inventory_slot = *(u32 *)stored_item;
            GAME_STATE->item_list[entry_index] = inventory_slot;
            player->actor.action_work.player.input_flags |= PLAYER_PICKUP_DUE;
            stored_item->subtype = 0;
            stored_item->kind = ITEM_KIND_NONE;
            update_map_cell_flags_with_item_limit(dungeon_ground_item_positions[stored_index].x, dungeon_ground_item_positions[stored_index].y, TILE_HAS_ITEM);
            player->action_item = inventory_slot;
        }
    }
    clear_byte_and_advance(message);
    display_text_with_fullwidth_adjustment(message_handle);
    return 1;
}
