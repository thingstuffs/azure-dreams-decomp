#include "common.h"
#include "town/scene.h"
#include "town/shop.h"


/* Returns 20 minus the value from count_town_items. */
s32 get_20_minus_value(void) {
    return 0x14 - count_town_items();
}
