#include "common.h"
#include "town.h"
#include "town/scene/primary_price_data.h"

#include "town/scene/record_queries.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

s32 test_town_counter_threshold(void) { return town_scene_root->town_state->town_money >= town_primary_price; }
