#include "common.h"
#include "town/shop.h"
#include "town/shop/shop_window_layout_g00610.h"

/* Update colors and selection markers for up to five items on the current page. Hide just the selection markers on
 * unused rows. */
void update_current_shop_page(struct ShopWindow *list) {
    s32 slot;

    for (slot = 0; slot < 5; slot++) {
        s32 entry_index = list->page * 5 + slot;
        if (entry_index >= list->entry_count) {
            break;
        }
        set_shop_slot_colors(list, entry_index);
    }

    for (; slot < 5; slot++) {
        list->widgets->rows[SHOP_ROW_SELECTION][slot]->handler = 0;
    }
}
