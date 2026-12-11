#include "town/shop/shop_window_layout_g00610.h"
#include "town/shop/position.h"
#include "slus.h"

void position_shop_row_widgets(ShopWindow *menu) {
    ShopWindowWidgets *widgets;

    menu->widgets->cursor->position->x = -0x58;
    menu->widgets->cursor->position->y = (s16)(((menu->selected_entry % 5) * 0x10) + 8);
    menu->widgets->row_highlight->position->x = 0;
    widgets = menu->widgets;
    widgets->row_highlight->position->y = (s16)(widgets->cursor->position->y - 9);
}
