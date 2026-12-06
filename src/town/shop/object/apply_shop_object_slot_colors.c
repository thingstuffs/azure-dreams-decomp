#include "common.h"
#include "m2c_compat.h"
#include "shared/dungeon_effect_views.h"
#include "town/shop/object.h"
#include "town/shop.h"

struct TownObject;


/* Pass the object's data at offset 0x20 and its unk_08 value to set_shop_slot_colors. */
void apply_shop_object_slot_colors(ObjectNodeHeader *node) {
    EffectStateWordView *data;

    data = NODE_BODY(node);
    set_shop_slot_colors((struct TownObject *)(data), data->selected_entry);
}
