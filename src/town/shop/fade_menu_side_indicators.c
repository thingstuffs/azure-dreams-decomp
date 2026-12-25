#include "common.h"
#include "engine/graphics.h"
#include "town/shop.h"
#include "town/shop/item/update_item_menu_record_g01150.h"
#include "engine/effect.h"


/* Resets the object substate and its two referenced resources. */
void fade_menu_side_indicators(ItemMenuObject *menu) {
    advance_timed_tagged_stream(&menu->cursor);
    fade_color_to_gray(menu->parts[38], 0);
    fade_color_to_gray(menu->parts[39], 0);
}
