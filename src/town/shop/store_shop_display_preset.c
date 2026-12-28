#include "common.h"
#include "town/shop/resource_entry_initialization_g01156.h"
#include "town/shop.h"
#include "town/data.h"
#include "town/shop/display_preset_data.h"

/* Store the table index and its two byte values in the object. */
void set_item_move_source_and_destination(ItemMenuInputObject *menu, s32 index) {
    menu->preset = index;
    menu->source_index = shop_display_presets[index][0];
    menu->destination_index = shop_display_presets[index][1];
}
