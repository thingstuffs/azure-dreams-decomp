/* The item menu child and the allocation of its display parts. */
#include "common.h"
#include "shared/menu_display.h"
#include "town/shop/item_menu_actions.h"
#include "shared/item_menu.h"
#include "engine/item.h"
#include "engine/texture.h"
#include "town.h"
#include "town/shop/object.h"

#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "engine/graphics.h"
#include "engine/util.h"
#include "town/menu/state.h"

#include "engine/node/registration.h"

/* Allocates the menu's display parts, gives 40 of them a shared vector and returns 1, or 0 on failure. */
static s32 try_alloc_item_menu_display_parts(ItemMenuObject *object, s32 entry_count) {
    s32 success = 0;
    ItemMenuPart **parts = rebuild_pointer_pool(object->allocations, entry_count, 12);

    object->parts = parts;
    if (parts != NULL) {
        object->part_vector.words.rotation_xy = display_vector_defaults.rotation_xy;
        object->part_vector.words.rotation_z_offset_x = display_vector_defaults.rotation_z_offset_x;
        object->part_vector.words.offset_yz = display_vector_defaults.offset_yz;
        set_menu_part_vectors(parts, &object->part_vector, ITEM_PART_COUNT);
        success = 1;
    }
    return success;
}

/* Allocates and initializes an item menu object, releasing its entries if display setup fails. */
ItemMenuObjectNode *create_item_menu_child_object(ObjectNodeHeader *owner) {
    ItemMenuObjectNode *object;
    ItemMenuObject *menu;

    object = (ItemMenuObjectNode *)alloc_flagged_object_node(0);
    menu = &object->menu;
    if (object != NULL) {
        if (try_alloc_item_menu_display_parts(menu, ITEM_PART_COUNT) != 0) {
            object->header.sprite = (struct SpriteFrameState *)&object->menu.links;
            menu->links.next = link_item_menu_object_entries(menu->parts);
            init_item_menu_state(menu, owner);
            register_node(&object->header, draw_tinted_node_sprites_scratch);
            return object;
        }
        release_null_terminated_entries(object->menu.allocations);
        object->header.flags |= NODE_REMOVE;
        object = NULL;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    return object;
}
