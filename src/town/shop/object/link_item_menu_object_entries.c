#include "town/data.h"
#include "common.h"
#include "shared/item_menu.h"
#include "engine/texture.h"
#include "town/shop/object.h"

/* Links the parts listed in a local copy of item_menu_chain_indices into the draw chain and returns its head. */
ItemMenuPart *link_item_menu_object_entries(ItemMenuPart **parts)
{
    u8 indices[sizeof(item_menu_chain_indices)];

    __builtin_memcpy(indices, item_menu_chain_indices, sizeof(indices));
    return build_reverse_indexed_chain(parts, indices, 0x28);
}
