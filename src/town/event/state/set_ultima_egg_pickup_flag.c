#include "shared/monster_ids.h"
#include "shared/item_ids.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/object_flags.h"
#include "engine/object.h"
#include "town.h"
#include "town/shop/item.h"

/* When a Hikewne egg is stored or carried, sets F_ultima_egg_pickup and flags the record for removal. */
void set_ultima_egg_pickup_flag(u16 *body) {
    if (serch_item_plown(MONSTER_HIKEWNE, ITEM_KIND_EGG) != 0) {
        set_resident_bitmap_bit(F_ultima_egg_pickup);
        body[-1] |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
