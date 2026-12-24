#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "town/shop.h"
#include "slus/data.h"

#include "town/shop/shop_window_layout_g00610.h"

/* Set a color slot's layer and end colors from the indexed flags and object palette. */
void set_shop_slot_colors(ShopWindow *window, s32 index)
{
    s32 slot = index % 5;
    u8 flags = window->items[index].flags;

    if (flags & SHOP_ENTRY_SELECTED) {
        window->widgets->rows[2][slot]->position->color.word = 0x40C020;
        window->widgets->rows[3][slot]->position->color.word = 0x40C020;
        window->widgets->rows[4][slot]->position->color.word = 0x40C020;
        window->widgets->rows[1][slot]->handler = shop_selected_slot_end_colors[window->price_mode];
        return;
    }

    if (flags & SHOP_ENTRY_UNAVAILABLE) {
        window->widgets->rows[2][slot]->position->color.word = 0x505050;
        window->widgets->rows[3][slot]->position->color.word = 0x505050;
        window->widgets->rows[4][slot]->position->color.word = 0x505050;
        window->widgets->rows[1][slot]->handler = 0;
        return;
    }

    window->widgets->rows[2][slot]->position->color.word = shared_primitive_color.word;
    window->widgets->rows[3][slot]->position->color.word = shared_primitive_color.word;
    window->widgets->rows[4][slot]->position->color.word = shared_primitive_color.word;
    window->widgets->rows[1][slot]->handler = 0;
}
