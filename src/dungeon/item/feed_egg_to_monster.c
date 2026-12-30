#include "shared/entity_action_selectors.h"
#include "shared/dungeon_item_entries.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "dungeon/player/state.h"
#include "dungeon/item/message.h"
#include "dungeon/item.h"

#include "shared/dungeon_floor.h"

/* Feeds an egg to a monster, which restores MP or drops the egg if it refuses it. Always ends the pending action. */
s32 feed_egg_to_monster(ActorRecord *target, DungeonItemEntry *item) {
    u32 selector_bits;

    if (!ITEM_TARGET_IS_RESUMED(target)) {
        display_actor_item_status_message(target, item);
        selector_bits = species_feed_gains[target->creature.species];
        if (feed_actor_restore_mp(target, (selector_bits >> FEED_EGG_SHIFT) & FEED_GAIN_MASK, NULL) == 0) {
            place_actor_item(target, item);
            return 1;
        }
        clear_item_slot(item);
    } else {
        display_formatted_context_message(egg_feeding_fallback_message);
    }

    g_dungeon_status.activity_counts.parts.pending_action_count -= 1;
    return 1;
}
