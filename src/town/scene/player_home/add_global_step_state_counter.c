#include "common.h"
#include "town/scene.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/money.h"

void add_shop_total_to_town_money(void) { town_scene_root->town_state->town_money += scene_shop_price_total; }
