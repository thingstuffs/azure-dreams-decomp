#include "common.h"
#include "town/shop/shop_window_layout.h"
#include "town/shop/position.h"

/* Places the shop window's left and right child elements at (-95, 48) and (97, 48). */
void position_shop_child_elements(ShopWindow *window) {
    window->widgets->left_child->position->x = -95;
    window->widgets->left_child->position->y = 48;
    window->widgets->right_child->position->x = 97;
    window->widgets->right_child->position->y = 48;
}
