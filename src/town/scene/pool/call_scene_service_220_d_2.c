#include "shared/item_ids.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"


/* Invokes the callback with values 2 and 13 and two zero arguments. */
void call_scene_service_220_d_2(void) {
    town_scene_root->services->set_item_w0(ITEM_WATER_MEDAL, ITEM_KIND_TOWN_ITEM, 0, 0);
}
