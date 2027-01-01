#include "town/data.h"
#include "common.h"
#include "shared/item_menu.h"
#include "engine/texture.h"
#include "town/shop/object.h"

/* Links the listed parts into the draw chain and returns its head. */
ItemMenuPart *link_item_menu_object_entries(ItemMenuPart **parts) {
    u8 indices[ITEM_PART_ORDER_LENGTH] = { ITEM_PART_DRAW_ORDER };

    return build_reverse_indexed_chain(parts, indices, ITEM_PART_COUNT);
}
