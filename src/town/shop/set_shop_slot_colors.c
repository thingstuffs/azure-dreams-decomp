#include "common.h"
#include "town/shop.h"
#include "slus/data.h"

#include "town/shop/shop_window_layout_g00610.h"

/* Set a color slot's layer and end colors from the indexed flags and object palette. */
void set_shop_slot_colors(ShopWindow *object, s32 index)
{
    s32 slot = index % 5;
    u8 flags = object->items[index].flags;

    if (flags & 0x20) {
        object->widgets->rows[2][slot]->position->color.word = 0x40C020;
        object->widgets->rows[3][slot]->position->color.word = 0x40C020;
        object->widgets->rows[4][slot]->position->color.word = 0x40C020;
        object->widgets->rows[1][slot]->handler = shop_selected_slot_end_colors[object->price_mode];
        return;
    }

    if (flags & 0x80) {
        object->widgets->rows[2][slot]->position->color.word = 0x505050;
        object->widgets->rows[3][slot]->position->color.word = 0x505050;
        object->widgets->rows[4][slot]->position->color.word = 0x505050;
        object->widgets->rows[1][slot]->handler = 0;
        return;
    }

    object->widgets->rows[2][slot]->position->color.word = shared_primitive_color.word;
    object->widgets->rows[3][slot]->position->color.word = shared_primitive_color.word;
    object->widgets->rows[4][slot]->position->color.word = shared_primitive_color.word;
    object->widgets->rows[1][slot]->handler = 0;
}
