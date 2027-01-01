/* Test and payment of the scene item's price. */
#include "town/scene.h"
#include "town/scene/service/price_threshold_data.h"

/* Test and payment of the scene item's price. */

#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

s32 can_afford_scene_item(void) { return town_scene_root->town_state->town_money >= scene_item_price[0]; }

void subtract_scene_item_price(void) { town_scene_root->town_state->town_money -= scene_item_price[0]; }
