#include "town/shop/shop_window_layout.h"
#include "town/shop/position.h"
#include "slus.h"

void position_shop_row_widgets(ShopWindow *menu) {
    ShopWindowWidgets *widgets;

    menu->widgets->cursor->position->x = -88;
    menu->widgets->cursor->position->y = ((menu->selected_entry % 5) * 16) + 8;
    menu->widgets->row_highlight->position->x = 0;
    widgets = menu->widgets;
    widgets->row_highlight->position->y = widgets->cursor->position->y - 9;
}
