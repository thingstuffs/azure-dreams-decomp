/* Shop subrecord values. */
#include "town/shop/shop_subrecord_values_g00611.h"
#include "town/shop/shop_window_layout_g00610.h"
#include "town/shop.h"
#include "town/shop/item.h"

/* Set the decrease or increase indicator color when the current and target values differ. */
void set_shop_change_indicator_color(ShopWindow *window, s32 new_page) {
    ShopWindowWidgets *widgets;
    s32 current_page;
    ItemMenuPart **indicator_entry;

    current_page = window->page;
    if (current_page != new_page) {
        widgets = window->widgets;
        if (current_page >= new_page) {
            indicator_entry = &widgets->left_child;
        } else {
            indicator_entry = &widgets->right_child;
        }
        (*indicator_entry)->position->color.word = 0xE0E0E0;
    }
}

/* Set two subrecord values and run their associated update routines. */
void set_shop_page_and_selection(ObjectNodeHeader *node, s32 page, s32 selected_entry) {
    ShopWindow *window;

    window = NODE_BODY(node);
    window->selected_entry = selected_entry;
    set_shop_change_indicator_color(window, page);
    window->page = page;
    populate_shop_item_rows(window);
}
