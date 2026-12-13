#include "common.h"
#include "shared/item_menu.h"
#include "engine/texture.h"
#include "town/shop/object.h"

/* Links the parts listed in a local copy of D_800891F8 into the draw chain and returns its head. */
ItemMenuPart *link_item_menu_object_entries(ItemMenuPart **parts)
{
    u8 indices[sizeof(D_800891F8)];

    __builtin_memcpy(indices, D_800891F8, sizeof(indices));
    return build_reverse_indexed_chain(parts, indices, 0x28);
}
