#include "common.h"
#include "engine/graphics.h"
#include "town/shop.h"
#include "town/shop/item/update_item_menu_record_g01150.h"
#include "engine/effect.h"


/* Update of the item menu: advances the cursor's animation and fades the two side indicators. */
void fade_menu_side_indicators(ItemMenuObject *menu) {
    advance_timed_tagged_stream(&menu->cursor);
    fade_color_to_gray(menu->parts[ITEM_PART_PREVIOUS_PAGE], 0);
    fade_color_to_gray(menu->parts[ITEM_PART_NEXT_PAGE], 0);
}
