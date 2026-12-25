#include "town/data.h"
#include "common.h"
#include "shared/item_menu.h"
#include "engine/texture.h"
#include "town/shop/object.h"

/* Links the listed parts into the draw chain and returns its head. */
ItemMenuPart *link_item_menu_object_entries(ItemMenuPart **parts)
{
    u8 indices[41] = {
        2, 3, 0, 1, 38, 39, 5, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
        26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 4, 40
    };

    return build_reverse_indexed_chain(parts, indices, 0x28);
}
