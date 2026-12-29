#include "common.h"
#include "engine/texture.h"
#include "town/shop.h"


/* Links the indexed parts with limit 41 and returns the chain head. */
ItemMenuPart *link_storage_owner_menu_parts(ItemMenuPart **parts) {
    return build_reverse_indexed_chain(parts, storage_owner_chain_indices, 41);
}
