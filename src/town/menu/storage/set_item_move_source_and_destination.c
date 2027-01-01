#include "common.h"
#include "town/menu/storage/item_transfer_menu.h"
#include "town/shop.h"
#include "town/data.h"
#include "town/shop/display_preset_data.h"

/* Save the active list and read the source and destination indices from its preset. */
void set_item_move_source_and_destination(ItemMenuInputObject *menu, s32 index) {
    menu->active_list = index;
    menu->source_index = item_move_menu_order_presets[index][0];
    menu->destination_index = item_move_menu_order_presets[index][1];
}
