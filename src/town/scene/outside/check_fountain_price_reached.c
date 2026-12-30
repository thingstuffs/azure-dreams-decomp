#include "shared/item_ids.h"
#include "shared/town_building_ids.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene.h"
#include "shared/dungeon_item_entries.h"

/* Returns whether the town progress total has reached the price of the fountain building. */
s32 check_fountain_price_reached(void) {
    DungeonItemEntry building;

    building.kind = ITEM_KIND_BUILDING;
    building.subtype = TOWN_BUILDING_FOUNTAIN;
    return (u32)town_scene_root->event_data[TOWN_PROGRESS_TOTAL_ENTRY].progress.value >=
           town_scene_root->services->get_item_buy_money(&building);
}
