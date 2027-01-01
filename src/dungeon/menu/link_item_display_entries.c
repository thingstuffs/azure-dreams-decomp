#include "engine/texture.h"
#include "dungeon/menu_cache.h"

/* The last value marks the end of the chain order. */
const u8 cached_item_part_order[ITEM_PART_ORDER_LENGTH] __attribute__((aligned(1))) = {
    ITEM_PART_DRAW_ORDER,
};

/* Link the 40 item display parts in draw order. */
ItemMenuPart *link_item_display_entries(ItemMenuPart **entries) {
    return build_reverse_indexed_chain(entries, cached_item_part_order, ITEM_PART_COUNT);
}
