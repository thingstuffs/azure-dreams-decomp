/* Actor display resource and its file-private helper. */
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

/* Global 32-bit flags word D_800814A0 (same global touched by the
 * func_8004B530 / set_object_cleanup_flag / set_object_and_global_removal_flag family, see code9.c). Here
 * retail reuses a single lui-based base register for both the load and the
 * store, so declare it as a >8B struct to force gcc to materialize one
 * shared %hi/%lo address instead of the two-independent-lui -G0 shape. */
extern void register_node(void *a0, void *a1);
/* Same callback registered by func_80050EF8 via func_8004491C in this
 * overlay -- a real code symbol, not the data global m2c guessed. */

/* Allocates actor display entries, shares a default vector across 40 entries, and reports success. */
static s32 load_actor_display_resource(ItemMenuObject *object, s32 entry_count) {
    s32 success = 0;
    ItemMenuPart **parts = rebuild_pointer_pool(object->allocations, entry_count, 12);

    object->parts = parts;
    if (parts != 0) {
        object->part_vector.words.unk0 = display_vector_defaults.unk0;
        object->part_vector.words.unk4 = display_vector_defaults.unk4;
        object->part_vector.words.unk8 = display_vector_defaults.unk8;
        set_menu_part_vectors(parts, &object->part_vector, 40);
        success = 1;
    }
    return success;
}

/* Allocates and initializes an item menu object, releasing its entries if display setup fails. */
ItemMenuObjectNode *create_item_menu_child_object(ItemMenuStateNode *owner)
{
    ItemMenuObjectNode *object;
    ItemMenuObject *menu;

    object = (ItemMenuObjectNode *)allocate_flagged_object_node(0);
    menu = &object->menu;
    if (object != 0) {
        if (load_actor_display_resource(menu, 0x28) != 0) {
            object->header.sprite = (struct SpriteFrameState *)&object->menu.links;
            menu->chain = link_item_menu_object_entries(menu->parts);
            initialize_item_menu_state(menu, owner);
            register_node(object, (void *)draw_tinted_node_sprites_scratch);
            return object;
        }
        release_null_terminated_entries(object->menu.allocations);
        object->header.flags |= 0x8000;
        object = 0;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    return object;
}
