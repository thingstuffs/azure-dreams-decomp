#include "common.h"
#include "engine/texture.h"
#include "town/shop.h"


/* Links the indexed parts with limit 41 and returns the chain head. */
void *link_storage_owner_menu_parts(void *target) {
    return build_reverse_indexed_chain(target, storage_owner_chain_indices, 41);
}
