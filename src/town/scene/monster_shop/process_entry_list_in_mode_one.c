#include "common.h"
#include "town/scene.h"
#include "town/shop.h"

/* process_flagged_entries_after_header is a copy of sell_flagged_entries; it takes a pointer to a list of
 * four-byte entries. */


/* Run the sale transaction on the shop goods after the header, skipping furniture. */
void process_entry_list_in_mode_one(void) {
    process_flagged_entries_after_header(shop_scene_goods_entries);
}
