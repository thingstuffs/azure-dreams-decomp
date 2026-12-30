#include "shared/entity_action_selectors.h"
#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"

#include "dungeon/player/item.h"
#include "dungeon/actor.h"
#include "dungeon/item.h"
#include "dungeon/system.h"
#include "dungeon/item/message.h"

struct DroppedObjectMotionBody;
#include "dungeon/player/state.h"
#include "dungeon/player/state/clear_slot_and_update_linked_state_api.h"

#include "dungeon/item/category.h"
#include "shared/dungeon_floor.h"
#include "dungeon/player.h"

/* Use an item: attack with it, queue the player's use, or feed it to the actor, who drops it if the feeding fails. */
s32 use_item_without_own_effect(ActorRecord *target, DungeonItemEntry *item, s16 action_type,
                                struct DroppedObjectMotionBody *thrown) {
    s32 item_index;
    s32 category_index;
    ItemRecord *item_entries;
    u16 *selector_table;
    s32 selector;
    u16 selector_bits;

    if (action_type == ITEM_ACTION_THROW_HIT) {
        return resolve_item_attack(item, thrown);
    }
    if (target == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_mode_selected_item_action(target, &view_reference_entity, &reference_tile_object, target);
        return 0;
    }
    if (!ITEM_TARGET_IS_RESUMED(target)) {
        display_actor_item_status_message(target, item);
        category_index = item->kind;
        item_index = item->subtype;
        item_entries = item_category_groups[category_index].records.full;
        if (!((s16)item_entries[item_index].flags & ITEM_METAL)) {
            selector = species_feed_gains[target->creature.species] & FEED_GAIN_MASK;
        } else {
            selector_table = species_feed_gains;
            selector_bits = selector_table[target->creature.species];
            selector = (selector_bits >> FEED_EQUIPMENT_SHIFT) & FEED_GAIN_MASK;
        }
        if (feed_actor_restore_mp(target, selector, item) == 0) {
            place_actor_item(target, item);
            return 1;
        }
        clear_item_slot(item);
    } else {
        display_formatted_context_message(&item_target_action_fallback_message);
    }
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
