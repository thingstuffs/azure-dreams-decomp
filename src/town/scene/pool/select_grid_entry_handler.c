#include "shared/item_ids.h"
#include "common.h"
#include "town/scene/object.h"
#include "town/scene.h"
#include "town/scene/entry_requests.h"


/* Finds the Water Medal among the carried items and passes its index, or -1, to remove_carried_item_and_compact_list. */
void remove_carried_water_medal(void) {
    remove_carried_item_and_compact_list(find_carried_item_index(ITEM_KIND_TOWN_ITEM, ITEM_WATER_MEDAL));
}
