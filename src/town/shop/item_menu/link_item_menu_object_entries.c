#include "town/data.h"
#include "common.h"
#include "shared/item_menu.h"
#include "engine/texture.h"
#include "town/shop/object.h"

/* Links the listed parts into the draw chain and returns its head. */
ItemMenuPart *link_item_menu_object_entries(ItemMenuPart **parts) {
    u8 indices[ITEM_PART_ORDER_LENGTH] = {
        ITEM_PART_LEFT_PANEL, ITEM_PART_RIGHT_PANEL, ITEM_PART_LEFT_FRAME, ITEM_PART_RIGHT_FRAME, ITEM_PART_PREVIOUS_PAGE, ITEM_PART_NEXT_PAGE, ITEM_PART_SECOND_CURSOR, ITEM_PART_NAME_BASE, 17, 18, 19, 20, 21, 22, 23, 24, 25, ITEM_PART_ICON_BASE, 7, 8, 9, 10, 11, 12, 13, 14, 15,
        ITEM_PART_LABEL_BASE, 27, 28, 29, 30, 31, 32, 33, 34, 35, ITEM_PART_R2_MARKER, ITEM_PART_L2_MARKER, ITEM_PART_CURSOR, ITEM_PART_COUNT
    };

    return build_reverse_indexed_chain(parts, indices, ITEM_PART_COUNT);
}
