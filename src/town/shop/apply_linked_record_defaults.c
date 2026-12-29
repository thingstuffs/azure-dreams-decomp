#include "common.h"
#include "shared/resident_resources.h"
#include "slus.h"
#include "town/shop.h"
#include "town/shop/shop_window_layout_g00610.h"


/* Initializes the cursor from shop_cursor_template and the linked handle, then installs cached_item_secondary_cursor. */
void initialize_alternate_storage_cursors(AlternateStorageOwner *record) {
    initialize_scaled_entry_cursor(&record->cursor, &shop_cursor_template, &record->parts[ITEM_PART_CURSOR]->handler);
    record->parts[ITEM_PART_SECOND_CURSOR]->handler = cached_item_secondary_cursor;
}
