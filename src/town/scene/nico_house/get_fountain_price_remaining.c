#include "shared/item_ids.h"
#include "shared/town_building_ids.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "shared/dungeon_item_entries.h"

/* Return the price of the fountain building minus the town progress total. */
s32 get_fountain_price_remaining(void) {
    DungeonItemEntry building;

    building.kind = ITEM_KIND_BUILDING;
    building.subtype = TOWN_BUILDING_FOUNTAIN;
    return town_scene_root->services->get_item_buy_money(&building) -
           town_scene_root->event_data[TOWN_PROGRESS_TOTAL_ENTRY].progress.value;
}
