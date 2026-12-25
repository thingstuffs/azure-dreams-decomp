#include "common.h"
#include "town/scene/shop_entry_buffer.h"
#include "town/scene.h"

/* process_flagged_entries_after_header is a copy of sell_flagged_entries; it takes a pointer to a list of
 * four-byte entries. */


/* Sells the flagged entries of the scene shop list. */
void sell_scene_shop_item_entries(void) {
    process_flagged_entries_after_header(scene_shop_item_entries);
}
