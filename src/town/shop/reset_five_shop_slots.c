#include "common.h"
#include "town/shop/shop_window_layout.h"

#include "slus.h"
#include "town/shop.h"

/* Resets five slots and clears their associated resource handles. */
void reset_five_shop_slots(ShopWindow *owner) {
    ShopWindowWidgets *widgets = owner->widgets;
    s32 slot_index;

    for (slot_index = 0; slot_index < 5; slot_index++) {
        widgets->rows[SHOP_ROW_ICON][slot_index]->handler = NULL;
        flag_optional_object_for_removal(widgets->rows[SHOP_ROW_NAME][slot_index]->handler);
        widgets->rows[SHOP_ROW_NAME][slot_index]->handler = NULL;
        flag_optional_object_for_removal(widgets->rows[SHOP_ROW_PRICE][slot_index]->handler);
        widgets->rows[SHOP_ROW_PRICE][slot_index]->handler = NULL;
        flag_optional_object_for_removal(widgets->rows[SHOP_ROW_ITEM_DETAILS][slot_index]->handler);
        widgets->rows[SHOP_ROW_ITEM_DETAILS][slot_index]->handler = NULL;
    }
}
