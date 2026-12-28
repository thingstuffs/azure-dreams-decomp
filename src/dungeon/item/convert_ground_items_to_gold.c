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

struct DroppedObjectMotionBody;
#include "dungeon/player/state.h"
#include "dungeon/player/state/clear_slot_and_update_linked_state_api.h"

#include "shared/dungeon_floor.h"

/* Handles the item that turns everything on the floor into gold coins: starts its use by the player, hands it to a
 * monster, or, when the use takes effect, converts every ground item. */
s32 convert_ground_items_to_gold(ActorRecord *target, DungeonItemEntry *action, s16 action_type,
    struct DroppedObjectMotionBody *action_param)
{
    s32 slot_index;
    u8 *cursor;
    u8 *buffer;

    if (action_type == 0xD) {
        return resolve_item_attack(action, action_param);
    }

    if (target == dungeon_player_actor) {
        ((PlayerRecord *)target)->pending_item_action = action;
        begin_mode_selected_item_action(target, &view_reference_entity, &reference_tile_object, target);
        return 0;
    }

    if ((u32)target < KSEG1_BASE) {
        cursor = get_unused_text_buffer();
        buffer = cursor;
        cursor = append_item_name_with_value(action, cursor);
        cursor = expand_text_control_codes(ground_item_to_gold_middle_text, cursor);
        cursor = append_entity_display_text(target, cursor);
        cursor = expand_text_control_codes(ground_item_to_gold_period, cursor);
        cursor = append_sixteen_frame_wait(cursor);
        clear_byte_and_advance(cursor);
        display_text_with_fullwidth_adjustment(buffer);

        if (feed_actor_restore_mp(target, species_feed_gains[target->creature.species] & FEED_GAIN_MASK, action) == 0) {
            place_actor_item(target, action);
            return 1;
        }
    } else {
        create_fullscreen_fade(1, 8);
        play_sound_if_enabled(0x80F);
        for (slot_index = 0; slot_index < GROUND_ITEM_COUNT; slot_index++) {
            if (dungeon_ground_items[slot_index].kind != 0) {
                dungeon_ground_items[slot_index].kind = ITEM_KIND_COIN;
                dungeon_ground_items[slot_index].subtype = ITEM_GOLD_COIN;
                dungeon_ground_item_positions[slot_index].sprite_source_word = lookup_item_category_mapped_value(ITEM_KIND_COIN, ITEM_GOLD_COIN);
                dungeon_ground_items[slot_index].amount = random_dungeon_range_16(0x10, 0x18);
                dungeon_ground_items[slot_index].flags = 1;
            }
        }
    }
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    clear_item_slot(action);
    return 1;

}

