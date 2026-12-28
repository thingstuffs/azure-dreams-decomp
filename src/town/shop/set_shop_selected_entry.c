#include "common.h"
#include "town/shop/shop_window_layout_g00610.h"
#include "town/shop.h"
#include "slus.h"
#include "town/shop/position.h"



/* Select a shop entry and move the cursor and row highlight to its row on a page of five. */
void set_shop_selected_entry(ObjectNodeHeader *node, s32 selected_entry) {
    ShopWindow *record;

    record = NODE_BODY(node);
    record->selected_entry = selected_entry;
    position_shop_row_widgets(record);
}
