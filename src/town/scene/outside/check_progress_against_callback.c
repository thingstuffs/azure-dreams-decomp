#include "shared/item_ids.h"
#include "shared/town_building_ids.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene.h"



/* Checks whether the stored value is at least the callback result for query {5, 0x17}. */
s32 check_progress_against_callback(void) {
    s8 queryArgs[2];

    queryArgs[1] = ITEM_KIND_BUILDING;
    queryArgs[0] = TOWN_BUILDING_FOUNTAIN;
    return (u32)town_scene_root->event_data[TOWN_PROGRESS_TOTAL_ENTRY].progress.value
        >= town_scene_root->services->get_item_buy_money(queryArgs);
}
