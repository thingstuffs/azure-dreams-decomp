#include "common.h"
#include "engine/graphics.h"
#include "shared/item_menu.h"
#include "town/shop.h"
#include "town/shop/item/update_item_menu_record_g01150.h"
#include "town/shop/shop_window_layout_g00610.h"
#include "engine/effect.h"

/* Advances the cursor stream and fades the window's two page indicators according to the page edge flags. */
void fade_shop_change_indicators(ShopWindow *window) {
    advance_timed_tagged_stream(&window->cursor_record);
    fade_color_to_gray(window->widgets->left_child, window->page_edge_flags & SHOP_PAGE_IS_FIRST);
    fade_color_to_gray(window->widgets->right_child, window->page_edge_flags & SHOP_PAGE_IS_LAST);
}
