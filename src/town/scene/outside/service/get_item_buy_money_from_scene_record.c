#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"

/* Return the town service's buy price for square_scene_sale_item. */
s32 get_item_buy_money_from_scene_record(void) {
    return town_scene_root->services->get_item_buy_money(&square_scene_sale_item);
}
