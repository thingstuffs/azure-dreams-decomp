#include "shared/item_ids.h"
#include "modules/town_ovl_3ef1c8.h"
#include "town/scene.h"
#include "town/scene/hooks.h"

/* Returns whether either interaction check accepts the fixed ID/type pair 13 and 3. */
s32 has_held_or_carried_octopus_dumplings(void) {
    s32 result = 0;

    if ((is_held_item(ITEM_KIND_TOWN_ITEM, ITEM_OCTOPUS_DUMPLINGS) != 0) ||
        (has_carried_item(ITEM_KIND_TOWN_ITEM, ITEM_OCTOPUS_DUMPLINGS) != 0)) {
        result = 1;
    }
    return result;
}
