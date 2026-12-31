#include "common.h"
#include "shared/menu_display.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "engine/graphics.h"
#include "engine/item.h"
#include "engine/menu.h"
#include "engine/node/allocation.h"
#include "engine/node/registration.h"
#include "engine/texture.h"
#include "engine/util.h"
#include "town/shop.h"
#include "town/shop/item.h"
#include "town/shop/item_menu/item_menu_display_lifecycle.h"
#include "town/shop/item_menu_cursor_transition_g00601.h"

/* Creation of the item list menu: its row panel, its fields and position, its display parts and the object.
 *
 * Inferred to be one original file, not proven: the routines stand side by side on the disc, and those that others
 * call are called only from near by. */

/* Build the outline and gradient fill for the item menu row panel. */
void init_item_menu_sub_record_pair(struct OutlinedGradientCommands *commands) {
    init_packet_pair_and_gradient(commands, &item_menu_gradient_panel_rectangle);
}

/* Store the item list menu's owner, the position of the chosen item, entry count and IDs, and initialize its row panel. */
void init_item_menu_record_fields(ItemMenuTransition *transition, ObjectNodeHeader *owner, s32 item_index,
                                  s32 entry_count, u8 *entry_ids) {
    transition->owner = owner;
    transition->item_index = item_index;
    transition->motion.entry_count = entry_count;
    transition->entry_ids = entry_ids;
    init_item_menu_sub_record_pair(&transition->row_panel);
}

/* Initialize a list object's configuration, position, and display entries. */
void init_item_menu_list_display(ItemMenuTransition *list_display, ObjectNodeHeader *owner, s32 item_index,
                                 s32 entryCount, s32 x, s32 y, u8 *entryIds) {
    init_item_menu_record_fields(list_display, owner, item_index, entryCount, entryIds);
    init_item_menu_list_position(&list_display->motion, &list_display->position_links, &list_display->display,
                                 &list_display->display_position, x, y);
    init_item_menu_list_entries(list_display);
}

/* Allocates menu display entries, copies the default vector, and shares it among the entries on success. */
static s32 load_item_menu_display_resource(ItemMenuTransition *transition, s32 entry_count) {
    s32 success = 0;
    ItemMenuPart **parts = rebuild_pointer_pool(transition->allocations, entry_count, 8);

    transition->parts = parts;
    if (parts != NULL) {
        transition->part_vector.words.rotation_xy = display_vector_defaults.rotation_xy;
        transition->part_vector.words.rotation_z_offset_x = display_vector_defaults.rotation_z_offset_x;
        transition->part_vector.words.offset_yz = display_vector_defaults.offset_yz;
        set_menu_part_vectors(parts, &transition->part_vector, ITEM_ROW_PART_COUNT);
        success = 1;
    }
    return success;
}

/* Creates a linked item menu display at the requested position and cleans up if resource loading fails. */
ObjectNodeHeader *create_item_menu_child_at_position(ObjectNodeHeader *parent, s32 x, s32 y, s32 item_index,
                                                     s32 entry_count, u8 *entry_ids) {
    ObjectNodeHeader *object;
    ItemMenuTransition *payload;

    object = alloc_list_node(0, &parent->next);
    if (object != NULL) {
        payload = NODE_BODY(object);
        if (load_item_menu_display_resource(payload, ITEM_ROW_PART_COUNT) != 0) {
            object->sprite = (SpriteFrameState *)&payload->position_links;
            payload->position_links.next = link_item_menu_display_entries(payload->parts);
            init_item_menu_list_display(payload, parent, item_index, entry_count, x, y, entry_ids);
            register_node(object, draw_tinted_node_sprites_scratch);
            object->update_callback = update_item_menu_object_animation;
        } else {
            release_null_terminated_entries(payload->allocations);
            object->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            object = NULL;
        }
    }
    return object;
}
