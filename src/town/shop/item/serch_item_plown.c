#include "common.h"
#include "town/shop/item_lookup.h"
#include "town/shop/item.h"

/* serch_item_plown: whether the player has the item, at home or carried. The id comes before the kind. */
s32 serch_item_plown(s32 item_id, s32 item_kind) {
    s32 found;

    found = 0;
    if (find_stored_item(item_id, item_kind) != NULL) {
        found = 1;
    } else if (find_carried_item(item_id, item_kind) != NULL) {
        found = 1;
    }
    return found;
}
