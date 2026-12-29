#include "common.h"
#include "shared/resident_resources.h"
#include "shared/item_menu.h"
#include "slus.h"
#include "town/shop/item.h"
#include "town/shop/shop_window_layout_g00610.h"

/* When the menu lists entries, start the cursor stream on part 4 and point part 5 at the cursor frame. */
void start_item_menu_cursor(ItemMenuObject *object) {
    if (object->menu->count != 0) {
        initialize_scaled_entry_cursor(&object->cursor, &shop_cursor_template,
                                       &object->parts[ITEM_PART_CURSOR]->handler);
        object->parts[ITEM_PART_SECOND_CURSOR]->handler = cached_item_secondary_cursor;
    }
}
