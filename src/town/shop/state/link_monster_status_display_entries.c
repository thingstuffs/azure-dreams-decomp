#include "common.h"
#include "engine/texture.h"
#include "town/shop/state.h"
#include "town/data.h"

/* Links the monster status entries through monster_display_chain_indices (limit 24) and returns the chain. */
ItemMenuPart *link_monster_status_display_entries(ItemMenuPart **parts) {
    return build_reverse_indexed_chain(parts, monster_display_chain_indices, TOWN_STATUS_PART_COUNT);
}
