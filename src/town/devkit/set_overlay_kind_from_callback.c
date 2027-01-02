#include "town/devkit/runtime_callback_owner_data.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "town/devkit.h"
#include "town/devkit/mode.h"

/* Gives the script the price of the stored item; the script names it as the cost of the arcade. */
void set_overlay_kind_from_callback(void) {
    DungeonItemEntry item;
    s32 *building_price;

    item = devkit_kind_lookup_key;
    building_price = (s32 *)(devkit_flag_page_work.image_base + (s32)&script_building_price);
    *building_price = devkit_kind_callback_owner[0]->get_item_buy_money(&item);
}
