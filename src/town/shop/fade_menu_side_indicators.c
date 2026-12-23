#include "common.h"
#include "engine/graphics.h"
#include "town/shop.h"
#include "town/shop/item/update_item_menu_record_g01150.h"
#include "engine/effect.h"


/* Resets the object substate and its two referenced resources. */
void fade_menu_side_indicators(ShopRecordResetObject *menu) {
    advance_timed_tagged_stream(&menu->stream_state);
    fade_color_to_gray(menu->record_resources[38], 0);
    fade_color_to_gray(menu->record_resources[39], 0);
}
