#include "dungeon/system.h"
#include "dungeon/system/random_range.h"
#include "shared/dungeon_item_entries.h"
#include "shared/item_ids.h"
#include "shared/entity_action_selectors.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"

#include "dungeon/player/item.h"
#include "dungeon/actor.h"
#include "dungeon/item.h"
#include "engine/menu.h"
#include "dungeon/item/message.h"
#include "dungeon/item/state.h"
#include "dungeon/effect/screen.h"

extern s32 resolve_item_attack(struct DungeonItemEntry *, s32); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */
#include "dungeon/player/state/clear_slot_and_update_linked_state_api.h"

#include "shared/dungeon_floor.h"

/* Handles a target or active-slot update and decrements the shared count on completion. */
s32 convert_ground_items_to_gold(ActorRecord *target, s32 action, s16 action_type, s32 action_param)
{
    s32 slot_index;
    DungeonItemPosition *slot_data;
    DungeonItemEntry *slot_state;
    u8 *table_base;
    DungeonGlobalStatus *status;
    s32 first_arg;
    u8 *cursor;
    u8 *buffer;
    void *saved_context;

    if (action_type == 0xD) {
        return resolve_item_attack(action, action_param);
    }

    if (target == dungeon_actor_ring_anchor) {
        ((PlayerRecord *)target)->pending_item_action = action;
        begin_mode_selected_item_action(target, &view_reference_entity, &reference_tile_object, target);
        return 0;
    }

    if ((u32)target <= 0x9FFFFFFF) {
        cursor = get_unused_text_buffer();
        first_arg = action;
        buffer = cursor;
        saved_context = buffer;
        cursor = append_item_name_with_value(first_arg, buffer);
        cursor = expand_text_control_codes(ground_item_to_gold_middle_text, cursor);
        cursor = append_entity_display_text(target, cursor);
        cursor = expand_text_control_codes(ground_item_to_gold_period, cursor);
        cursor = write_status_prefix_bytes(cursor);
        clear_byte_and_advance(cursor);
        display_text_with_fullwidth_adjustment(saved_context);

        first_arg = entity_action_selectors[target->species] & 3;
        if (feed_actor_restore_mp(target, first_arg, action) == 0) {
            place_actor_item(target, action);
            return 1;
        }
        /* BYTES: The status block is reached through the page base; naming it as g_dungeon_status changes the compiled unit. */
        table_base = (u8 *)0x80080000;
    } else {
        create_fullscreen_fade(1, 8);
        play_sound_if_enabled(0x80F);
        slot_index = 0;
        slot_data = dungeon_ground_item_positions;
        for (; slot_index < 0x40; slot_index++) {
            slot_state = &dungeon_ground_items[slot_index];
            if (slot_state->kind != 0) {
                slot_state->kind = ITEM_KIND_COIN;
                slot_state->subtype = ITEM_GOLD_COIN;
                slot_data->sprite_source_word = (s32)(unsigned long)lookup_item_category_mapped_value(ITEM_KIND_COIN, ITEM_GOLD_COIN);
                slot_state->amount = random_dungeon_range_16(0x10, 0x18);
                slot_state->flags = 1;
            }
            slot_data++;
        }
        /* BYTES: The status block is reached through the page base; naming it as g_dungeon_status changes the compiled unit. */
        table_base = (u8 *)0x80080000;
    }
    status = (DungeonGlobalStatus *)(table_base + 0x3460);
    status->activity_counts.parts.pending_action_count--;
    clear_item_slot(action);
    return 1;

}

