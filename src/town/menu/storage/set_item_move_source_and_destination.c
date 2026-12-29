#include "common.h"
#include "town/shop/resource_entry_initialization_g01156.h"
#include "town/shop.h"
#include "town/data.h"
#include "town/shop/display_preset_data.h"

/* Save the item move preset and load its two bytes as the source and destination indices. */
void set_item_move_source_and_destination(ItemMenuInputObject *menu, s32 index) {
    menu->preset = index;
    menu->source_index = item_move_menu_order_presets[index][0];
    menu->destination_index = item_move_menu_order_presets[index][1];
}
