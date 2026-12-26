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

/* Handle an item against a target using its type flags, decrementing the counter on fallback. */
s32 feed_egg_to_monster(ActorRecord *target, DungeonItemEntry *item) {
    u32 type_flags;

    if ((u32)target < KSEG1_BASE) {
        display_actor_item_status_message(target, item);
        type_flags = entity_action_selectors[target->species];
        if (feed_actor_restore_mp(target, (type_flags >> FEED_EGG_SHIFT) & FEED_GAIN_MASK, 0) == 0) {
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
