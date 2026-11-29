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


typedef struct Ctx {
    u8 pad0[0xA2];
    u16 flags;
    u8 pad1[0x18];
    void *link;
    u8 pad2[0x3B];
    u8 done;
    s32 total;
    s16 mode;
} Ctx;

typedef struct Unit {
    u8 pad[0x88];
    s16 id;
} Unit;

extern char D_80088A80[];
extern char dungeon_ground_item_collect_obtained_tail_message[];
extern char dungeon_ground_item_you_are_on_first_lead_message[];
extern char dungeon_ground_item_you_are_on_second_lead_message[];
extern char dungeon_ground_item_obtained_first_tail_message[];
extern char dungeon_ground_item_two_familiars_first_line_message[];
extern char dungeon_ground_item_two_familiars_second_line_message[];
extern char dungeon_ground_item_bag_full_message[];
extern char dungeon_ground_item_you_are_on_third_lead_message[];
extern char dungeon_ground_item_obtained_second_tail_message[];

#include "dungeon/item.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "engine/item.h"

/* Picks up an item, applying special effects or moving it into inventory. */
s32 collect_ground_item(Ctx *ctx, char *text, SpriteFrameState *sprite, Unit *unit) {
    GameWork *sys;
    s32 item_lookup;
    s16 item_id;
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
    s32 unused_three;
    DungeonItemEntry *inventory_slot;
    u8 *active_effect;
    s32 consumed_id;
    s16 stored_id;
    DungeonItemEntry *pickup_slot;
    DungeonItemEntry *ground_items;
    DungeonItemEntry *special_items;
    DungeonItemEntry *consumed_items;
    s32 item_kind;

    sys = &g_game_work;
    item_lookup = find_floor_item_at_world_position(sprite->tile_x, sprite->tile_y, unit->id);
    item_id = item_lookup;
    if (item_id < 0) {
        if (ctx->mode < 0) {
            return 1;
        }
        begin_player_trap_trigger(ctx, text, sprite, unit);
        return 0;
    }
    message_handle = get_unused_text_buffer();
    message = write_text_byte_and_advance(8, message_handle);
    if (held_item_kind_alias != 0) {
        clear_byte_and_advance(expand_text_control_codes(D_80088A80, append_item_name_with_value(&dungeon_ground_items[item_id], expand_text_control_codes(dungeon_ground_item_you_are_on_first_lead_message,
            message))));
        display_text_with_fullwidth_adjustment(message_handle);
        return 1;
    }
    free_slot = find_last_zero_entry_run_start();
    free_entry = find_and_clear_empty_item_slot();
    if ((GAME_STATE->log.head.flags & 1) == 0) {
        if ((sys->buttons & 0x20) != 0) {
            append_packed_action_record(unit, 64, 0, 0);
            clear_byte_and_advance(expand_text_control_codes(D_80088A80, append_item_name_with_value(&dungeon_ground_items[item_id], expand_text_control_codes(dungeon_ground_item_you_are_on_second_lead_message,
                message))));
            display_text_with_fullwidth_adjustment(message_handle);
            return 1;
        }
    } else {
        active_effect = advance_monster_timed_sequence();
        if (active_effect != 0) {
            if ((active_effect[1] & 0xF8) == 0x40) {
                return 1;
            }
            read_monster_script_entry();
        }
    }
    ground_items = dungeon_ground_items;
    ground_item = &ground_items[(s16) item_lookup];
    if ((ground_item->kind == ITEM_KIND_COIN) || ((ground_item->kind == 12) && (ground_item->unk_00 == ITEM_BLUE_COLLAR))
        || ((ground_item->kind == ITEM_KIND_EGG) && (ground_item->unk_00 == MONSTER_HIKEWNE))) {
        named_item = &dungeon_ground_items[(s16) item_lookup];
        message = append_item_name_with_value(named_item, message);
        if (named_item->kind == ITEM_KIND_COIN) {
            message = expand_text_control_codes(dungeon_ground_item_collect_obtained_tail_message, message);
        } else {
            message = expand_text_control_codes(dungeon_ground_item_obtained_first_tail_message, message);
        }
        special_items = dungeon_ground_items;
        ctx->flags |= 0x80;
        special_item = &special_items[(s16) item_lookup];
        item_kind = special_item->kind;
        if (item_kind == 12) {
            message = expand_text_control_codes(dungeon_ground_item_two_familiars_second_line_message, write_text_byte_and_advance(10, expand_text_control_codes(dungeon_ground_item_two_familiars_first_line_message, write_text_byte_and_advance(10,
                message))));
            ctx->done = 1;
            if (GAME_STATE->familiar_direction[0] != 3) {
                GAME_STATE->familiar_direction[1] = 3;
            } else {
                GAME_STATE->familiar_direction[1] = 5;
            }
            GAME_STATE->familiar_ai_mode[1] = 0;
        } else if (item_kind == ITEM_KIND_COIN) {
            pickup_value = get_scaled_byte_value(special_item);
            ctx->total += pickup_value;
            create_actor_value_popup(151, unit, (s16) pickup_value, 1);
        }
        consumed_id = (s16) item_lookup;
        pickup_slot = &GAME_STATE->pickup_item;
        consumed_items = dungeon_ground_items;
        consumed_item = &consumed_items[consumed_id];
        /* BYTES: Copy the four item bytes with a single word transfer. */
        *(u32 *)pickup_slot = *(u32 *)consumed_item;
        consumed_item->unk_00 = 0;
        consumed_item->kind = ITEM_KIND_NONE;
        update_map_cell_flags_with_item_limit(dungeon_ground_item_positions[consumed_id].x, dungeon_ground_item_positions[consumed_id].y, TILE_HAS_ITEM);
        ctx->link = pickup_slot;
    } else {
        slot_index = free_slot;
        entry_index = free_entry;
        if ((slot_index < 0) || (entry_index < 0)) {
            message = expand_text_control_codes(D_80088A80, append_item_name_with_value(&dungeon_ground_items[(s16) item_lookup], expand_text_control_codes(dungeon_ground_item_you_are_on_third_lead_message,
                write_text_byte_and_advance(10, expand_text_control_codes(dungeon_ground_item_bag_full_message, message)))));
        } else {
            stored_id = item_lookup;
            stored_item = &dungeon_ground_items[stored_id];
            message = expand_text_control_codes(dungeon_ground_item_obtained_second_tail_message, append_item_name_with_value(stored_item, message));
            inventory_slot = &GAME_STATE->items[slot_index];
            /* BYTES: Copy the four item bytes with a single word transfer. */
            *(u32 *)inventory_slot = *(u32 *)stored_item;
            GAME_STATE->item_list[entry_index] = inventory_slot;
            ctx->flags |= 0x80;
            stored_item->unk_00 = 0;
            stored_item->kind = ITEM_KIND_NONE;
            update_map_cell_flags_with_item_limit(dungeon_ground_item_positions[stored_id].x, dungeon_ground_item_positions[stored_id].y, TILE_HAS_ITEM);
            ctx->link = inventory_slot;
        }
    }
    clear_byte_and_advance(message);
    display_text_with_fullwidth_adjustment(message_handle);
    return 1;
}
