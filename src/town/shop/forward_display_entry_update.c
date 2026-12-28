#include "common.h"
#include "town/shop.h"


/* Forward the object and value to fill_actor_ability_and_item_slots. */
#include "dungeon/menu_cache_stats.h"

void forward_display_entry_update(ActorRecord *actor, ItemMenuPart **value) {
    fill_actor_ability_and_item_slots(actor, value);
}
