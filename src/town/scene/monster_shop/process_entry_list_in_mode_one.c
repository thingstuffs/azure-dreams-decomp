#include "common.h"
#include "town/scene.h"
#include "town/shop.h"

/* sell_flagged_entries_c is a copy of sell_flagged_entries; it takes a pointer to a list of
 * four-byte entries. */

/* Run the sale transaction on the shop goods after the header, skipping furniture. */
void process_entry_list_in_mode_one(void) {
    sell_flagged_entries_c(shop_scene_goods_entries);
}
