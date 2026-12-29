#include "shared/item_ids.h"
#include "common.h"
#include "town/scene/event.h"
#include "town/shop/object.h"

/* Add a Healing Herb to the town item list. */
void give_healing_herb(void) {
    DungeonItemEntry herb;

    herb.kind = ITEM_KIND_HERB;
    herb.subtype = ITEM_HEALING_HERB;
    herb.amount = 0;
    herb.flags = 0;
    append_town_item(&herb);
}
