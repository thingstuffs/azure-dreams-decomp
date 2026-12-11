#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"
#include "engine/item.h"
#include "engine/node.h"
#include "town/shop/item.h"
#include "engine/graphics.h"
#include "town/shop.h"
#include "town/menu.h"
#include "town/shop/shop_window_layout_g00610.h"

/* Allocate and initialize a paged item-list node, returning null on failure. */
void *allocate_paged_shop_item_list(ObjectNodeHeader *parent, s32 selected_index, s32 item_count, s32 page_index, s32 last_page, DungeonItemEntry *item_base,
    s32 display_mode)
{
    ObjectNodeHeader *node = allocate_flagged_object_node(0);
    ShopWindow *sub;

    if (node != 0) {
        sub = NODE_BODY(node);
        if (load_menu_display_resource(sub, 0x1F) != 0) {
            node->sprite = (SpriteFrameState *)&sub->links;
            sub->chain = link_shop_nodes_in_configured_order(sub->widgets);
            setup_shop_window(sub, parent, selected_index, item_count, page_index, last_page, item_base, display_mode);
            register_node(node, (void *)draw_tinted_node_sprites_scratch);
            return node;
        }
        release_null_terminated_entries((u16 **)&sub->part_buffer);
        node->flags |= 0x8000;
        node = 0;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    return node;
}
