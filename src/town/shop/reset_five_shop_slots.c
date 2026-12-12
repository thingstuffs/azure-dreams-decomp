#include "common.h"
#include "town/shop/shop_window_layout_g00610.h"

#include "slus.h"
#include "town/shop.h"

/* Resets five slots and clears their associated resource handles. */
void reset_five_shop_slots(ShopWindow *owner) {
    ShopWindowWidgets *widgets = owner->widgets;
    s32 slot_index;

    for (slot_index = 0; slot_index < 5; slot_index++) {
        widgets->rows[0][slot_index]->handler = 0;
        flag_optional_object_for_removal(widgets->rows[2][slot_index]->handler);
        widgets->rows[2][slot_index]->handler = 0;
        flag_optional_object_for_removal(widgets->rows[3][slot_index]->handler);
        widgets->rows[3][slot_index]->handler = 0;
        flag_optional_object_for_removal(widgets->rows[4][slot_index]->handler);
        widgets->rows[4][slot_index]->handler = 0;
    }
}
