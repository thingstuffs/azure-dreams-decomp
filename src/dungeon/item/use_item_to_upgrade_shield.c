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
/* Upgrades the player's shield by 1, up to 99, unless cursed or missing. A monster eats the item instead, and thrown
 * it attacks. */
s32 use_item_to_upgrade_shield(ActorRecord *target_addr, DungeonItemEntry *item, s16 action_type,
                               struct DroppedObjectMotionBody *thrown) {
    u8 *article_end;
    u8 *text_cursor;
    DungeonItemEntry *linked_item;
    u8 *text_start;

    if (action_type == ITEM_ACTION_THROW_HIT) {
        return resolve_item_attack(item, thrown);
    }

    if (target_addr == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_mode_selected_item_action(&dungeon_player_actor->actor, &view_reference_entity, &reference_tile_object,
                                        &dungeon_player_actor->actor);
        item->flags &= ~ITEM_IN_USE;
        return 0;
    }

    if (!ITEM_TARGET_IS_RESUMED(target_addr)) {
        display_actor_item_status_message(target_addr, item);
        if (feed_actor_restore_mp(target_addr, species_feed_gains[target_addr->creature.species] & FEED_GAIN_MASK,
                                  NULL) == 0) {
            place_actor_item(target_addr, item);
            return 1;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        clear_item_slot(item);
        return 1;
    }

    linked_item = dungeon_player_actor->actor.creature.shield;
    if (linked_item != NULL) {
        u8 *text_end;
        u8 *name_start;

        if (!(item->flags & ITEM_IN_USE)) {
            dungeon_player_actor->upgrade_effect_color = 0x802020;
            begin_player_directed_pose(dungeon_player_actor, &view_reference_entity, &reference_tile_object,
                                       equipment_upgrade_action_sequence, 0);
            item->flags |= ITEM_IN_USE;
            return 0;
        }

        if (!(linked_item->flags & ITEM_CURSED)) {
            u8 *next_cursor;

            text_start = get_unused_text_buffer();
            text_cursor = append_item_name_with_affixes(linked_item, text_start);
            if (linked_item->amount < 0x63) {
                linked_item->amount++;
            }
            text_cursor =
                append_article_a_and_two_sevens(expand_text_control_codes(equipment_upgrade_lead_text, text_cursor));
            next_cursor = expand_text_control_codes(equipment_upgrade_space_text, text_cursor);
            article_end = text_cursor - 2;
            text_cursor = next_cursor;
            next_cursor = append_item_name_with_value(linked_item, text_cursor);
            name_start = text_cursor;
            text_cursor = next_cursor;
            append_article_n_before_fullwidth_vowel(article_end, name_start);
            clear_byte_and_advance(expand_text_control_codes(equipment_upgrade_period, text_cursor));
        } else {
            text_start = get_unused_text_buffer();

            text_end = append_item_name_with_value(linked_item, text_start);
            clear_byte_and_advance(expand_text_control_codes(equipment_upgrade_cursed_item_message, text_end));
        }
        display_text_with_fullwidth_adjustment(text_start);
    } else {
        display_formatted_context_message(equipment_upgrade_no_equipment_message);
    }
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    clear_item_slot(item);
    return 1;
}
