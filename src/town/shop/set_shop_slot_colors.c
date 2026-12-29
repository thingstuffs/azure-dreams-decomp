#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "town/shop.h"
#include "slus/data.h"

#include "town/shop/shop_window_layout_g00610.h"

/* set_shop_slot_colors tints the three text components of a shop row together. */
enum ShopRowColor {
    SHOP_SELECTED_COLOR = 0x40C020, /* Highlight selected items in green */
    SHOP_UNAVAILABLE_COLOR = 0x505050, /* Dim unavailable items in grey */
};

/* Colour selected shop entries green and show the price mode's selection marker. Otherwise hide the marker and use
 * grey for unavailable items or the shared colour for the rest. */
void set_shop_slot_colors(ShopWindow *window, s32 index)
{
    s32 slot = index % 5;
    u8 flags = window->items[index].flags;

    if (flags & SHOP_ENTRY_SELECTED) {
        window->widgets->rows[SHOP_ROW_NAME][slot]->position->color.word = SHOP_SELECTED_COLOR;
        window->widgets->rows[SHOP_ROW_PRICE][slot]->position->color.word = SHOP_SELECTED_COLOR;
        window->widgets->rows[SHOP_ROW_ITEM_DETAILS][slot]->position->color.word = SHOP_SELECTED_COLOR;
        window->widgets->rows[SHOP_ROW_SELECTION][slot]->handler = shop_selected_slot_handlers[window->price_mode];
        return;
    }

    if (flags & SHOP_ENTRY_UNAVAILABLE) {
        window->widgets->rows[SHOP_ROW_NAME][slot]->position->color.word = SHOP_UNAVAILABLE_COLOR;
        window->widgets->rows[SHOP_ROW_PRICE][slot]->position->color.word = SHOP_UNAVAILABLE_COLOR;
        window->widgets->rows[SHOP_ROW_ITEM_DETAILS][slot]->position->color.word = SHOP_UNAVAILABLE_COLOR;
        window->widgets->rows[SHOP_ROW_SELECTION][slot]->handler = 0;
        return;
    }

    window->widgets->rows[SHOP_ROW_NAME][slot]->position->color.word = shared_primitive_color.word;
    window->widgets->rows[SHOP_ROW_PRICE][slot]->position->color.word = shared_primitive_color.word;
    window->widgets->rows[SHOP_ROW_ITEM_DETAILS][slot]->position->color.word = shared_primitive_color.word;
    window->widgets->rows[SHOP_ROW_SELECTION][slot]->handler = 0;
}
