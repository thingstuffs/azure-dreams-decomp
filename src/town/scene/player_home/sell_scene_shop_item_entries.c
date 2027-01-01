#include "common.h"
#include "town/scene/shop_entry_buffer.h"
#include "town/scene.h"

/* sell_flagged_entries_c is a copy of sell_flagged_entries; it takes a pointer to a list of
 * four-byte entries. */

/* Sells the flagged entries of the scene shop list. */
void sell_scene_shop_item_entries(void) {
    sell_flagged_entries_c(scene_shop_item_entries);
}
