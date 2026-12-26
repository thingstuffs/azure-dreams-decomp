#include "shared/item_ids.h"
#include "shared/town_building_ids.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"



/* Return the callback result for the pair (5, 0x17) minus the stored value. */
s32 get_query_minus_stored_progress(void) {
    s8 queryPair[2];

    queryPair[1] = ITEM_KIND_BUILDING;
    queryPair[0] = TOWN_BUILDING_FOUNTAIN;
    return town_scene_root->services->get_item_buy_money(queryPair)
    - town_scene_root->event_data[TOWN_PROGRESS_TOTAL_ENTRY].progress.value;
}
