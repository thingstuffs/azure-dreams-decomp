#include "common.h"
#include "town/shop/shop_window_layout_g00610.h"
#include "town/shop/storage_page.h"
#include "town/shop/state.h"
#include "slus/card_selection_display_data.h"
#include "slus/item_menu_primary_page_data.h"


/* Note whether the shop is on its first or last page, and draw the left or right mark when another page lies that
 * way. */
void update_shop_page_edge_flags(ShopWindow *window) {
    if (window->page > 0) {
        s32 branch_flags;

        window->widgets->left_child->handler = menu_left_marker_commands;
        branch_flags = window->page_edge_flags;
        branch_flags &= ~SHOP_PAGE_IS_FIRST;
        window->page_edge_flags = branch_flags;
    } else {
        s32 branch_flags;

        branch_flags = window->page_edge_flags;
        branch_flags |= SHOP_PAGE_IS_FIRST;
        window->page_edge_flags = branch_flags;
    }

    if (window->page < window->page_limit) {
        s32 clear_mask;

        clear_mask = ~SHOP_PAGE_IS_LAST;
        window->page_edge_flags &= clear_mask;

        window->widgets->right_child->handler = menu_right_marker_commands;
        return;
    }

    window->page_edge_flags |= SHOP_PAGE_IS_LAST;
}
