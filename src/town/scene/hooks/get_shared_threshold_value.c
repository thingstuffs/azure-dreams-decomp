#include "common.h"
#include "town/scene/hooks.h"
#include "town/scene/money.h"

/* Return the scene cost total. */
s32 get_shared_threshold_value(void) {
    return scene_shop_price_total;
}
