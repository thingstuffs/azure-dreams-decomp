#include "dungeon/player/state.h"
#include "dungeon/actor/status.h"
#include "dungeon/system.h"
#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"
#include "shared/entity_action_selectors.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "dungeon/player/item.h"
#include "dungeon/item/message.h"
#include "dungeon/player.h"
#include "dungeon/actor.h"

struct DungeonItemEntry;

#include "shared/dungeon_floor.h"

struct DroppedObjectMotionBody;
/* Applies an item effect to its target and prepares the resulting message. */
s32 apply_equipped_item_upgrade(ActorRecord *target_addr, DungeonItemEntry *item, s16 effect_type,
    struct DroppedObjectMotionBody *effect_value) {
    ActorRecord *actor;
    u8 *text_target;
    register u8 *text_cursor;
    DungeonItemEntry *linked_item;
    register u8 *text_start;


    if (effect_type == 0xD) {
        return resolve_item_attack(item, effect_value);
    }

    actor = dungeon_actor_ring_anchor;
    if (target_addr == actor) {
        u8 item_flags;
        s32 result;

        ((PlayerRecord *)actor)->pending_item_action = item;
        begin_mode_selected_item_action(actor, ((&view_reference_entity)), ((&reference_tile_object)), actor);
        item_flags = item->flags;
        result = 0;
        item->flags = item_flags & 0xDF;
        return result;
    }

    if ((u32)target_addr <= 0x9FFFFFFF) {
        display_actor_item_status_message(target_addr, item);
        if (feed_actor_restore_mp(target_addr, entity_action_selectors[target_addr->species] & 3, 0) == 0) {
            place_actor_item(target_addr, item);
            return 1;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        clear_item_slot(item);
        return 1;
    }

    linked_item = actor->shield.item;
    if (linked_item != 0) {
        if (!(item->flags & 0x20)) {
            u8 item_flags;
            register s32 result;

            ((PlayerRecord *)actor)->upgrade_effect_color = 0x802020;
            begin_parameterized_actor_action(actor, ((&view_reference_entity)), ((&reference_tile_object)), equipment_upgrade_action_sequence, 0);
            item_flags = item->flags;
            result = 0;
            item->flags = item_flags | 0x20;
            return result;
        }

        {
            u8 *text_end;
            u8 *message_end;

            if (!(linked_item->flags & 0x40)) {
                u8 *next_cursor;

                text_start = get_unused_text_buffer();
                text_cursor = append_item_name_with_affixes(linked_item, text_start);
                if (linked_item->amount < 0x63) {
                    linked_item->amount = (u8)linked_item->amount + 1;
                }
                text_cursor = append_value_seven_suffix(expand_text_control_codes(equipment_upgrade_lead_text, text_cursor));
                next_cursor = expand_text_control_codes(equipment_upgrade_space_text, text_cursor);
                text_target = text_cursor - 2;
                text_cursor = next_cursor;
                next_cursor = append_item_name_with_value(linked_item, text_cursor);
                message_end = text_cursor;
                text_cursor = next_cursor;
                copy_fullwidth_vowel_bytes(text_target, message_end);
                clear_byte_and_advance(expand_text_control_codes(equipment_upgrade_period, text_cursor));
            } else {
                text_start = get_unused_text_buffer();

                text_end = append_item_name_with_value(linked_item, text_start);
                clear_byte_and_advance(expand_text_control_codes(equipment_upgrade_cursed_item_message, text_end));
            }
        }
        display_text_with_fullwidth_adjustment(text_start);
    } else {
        display_formatted_context_message(equipment_upgrade_no_equipment_message);
    }
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    clear_item_slot(item);
    return 1;
}
