#include "common.h"
#include "town/scene/money.h"
#include "town/scene/primary_price_data.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

s32 subtract_primary_price(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    return (town_scene_root->town_state->town_money -= town_primary_price);
}
