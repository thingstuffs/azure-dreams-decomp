#include "common.h"
#include "town/scene/shop_registration_data.h"

#include "town/scene.h"

/* Caches the second D_800189D0 pair value in D_800189D4 and returns its first value. */
s32 cache_second_value_pair_and_return_first(void) {
    TownValuePair *values;

    values = D_800189D0;
    D_800189D4 = values->cached_value;
    return values->result;
}
