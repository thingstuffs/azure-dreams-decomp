#include "engine/texture.h"
#include "dungeon/menu_cache.h"

/* The last value marks the end of the chain order. */
const u8 cached_item_part_order[ITEM_PART_ORDER_LENGTH] __attribute__((aligned(1))) = {
    ITEM_PART_LEFT_PANEL, ITEM_PART_RIGHT_PANEL, ITEM_PART_LEFT_FRAME, ITEM_PART_RIGHT_FRAME, ITEM_PART_PREVIOUS_PAGE, ITEM_PART_NEXT_PAGE, ITEM_PART_SECOND_CURSOR,
    ITEM_PART_NAME_BASE, 17, 18, 19, 20, 21, 22, 23, 24, 25,
    ITEM_PART_ICON_BASE, 7, 8, 9, 10, 11, 12, 13, 14, 15,
    ITEM_PART_LABEL_BASE, 27, 28, 29, 30, 31, 32, 33, 34, 35, ITEM_PART_R2_MARKER, ITEM_PART_L2_MARKER,
    ITEM_PART_CURSOR, ITEM_PART_COUNT,
};

/* Link the 40 item display parts in draw order. */
ItemMenuPart *link_item_display_entries(ItemMenuPart **entries) {
    return build_reverse_indexed_chain(entries, cached_item_part_order, ITEM_PART_COUNT);
}
