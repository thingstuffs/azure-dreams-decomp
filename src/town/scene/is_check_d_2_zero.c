#include "shared/item_ids.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/hooks.h"

/* Return whether has_carried_item reports zero for (0xD, 2). */
s32 is_check_d_2_zero(void) {
    return has_carried_item(ITEM_KIND_TOWN_ITEM, ITEM_WATER_MEDAL) == 0;
}
