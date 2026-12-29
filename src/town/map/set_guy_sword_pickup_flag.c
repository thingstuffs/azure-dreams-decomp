#include "shared/item_ids.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/object_flags.h"
#include "engine/object.h"
#include "town/map.h"
#include "town/shop/item.h"

/* If the player has the Seraphim Sword, at home or carried, set F_guy_sword_pickup and mark the object for removal. */
void set_guy_sword_pickup_flag(u16 *body) {
    if (serch_item_plown(ITEM_SERAPHIM_SWORD, ITEM_KIND_SWORD) != 0) {
        set_resident_bitmap_bit(F_guy_sword_pickup);
        body[-1] |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
