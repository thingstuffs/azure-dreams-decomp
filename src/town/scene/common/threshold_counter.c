/* Threshold counter test and subtraction */
#include "town/scene.h"
#include "town/scene/service/price_threshold_data.h"

/* Private declarations retained from the member sources. */
/* Threshold counter test and subtraction */

#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"


s32 check_counter_threshold(void) { return town_scene_root->town_state->town_money >= scene_item_price_threshold[0]; }

void subtract_threshold_from_counter(void) { town_scene_root->town_state->town_money -= scene_item_price_threshold[0]; }
