#include "shared/item_ids.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"


/* Gives the player the Water Medal, if an item slot is free. */
void give_water_medal(void) {
    town_scene_root->services->set_item_w0(ITEM_WATER_MEDAL, ITEM_KIND_TOWN_ITEM, 0, 0);
}
