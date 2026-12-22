#include "common.h"
#include "town/scene.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/money.h"

void add_global_step_to_state_counter(void) { town_scene_root->town_state->town_money += scene_shop_price_total; }
