#include "engine/node/allocation.h"
#include "shared/menu_display.h"
/* Item menu display resource and its file-private helper. */
#include "common.h"
#include "shared/object_node.h"
#include "engine/item.h"
#include "engine/texture.h"
#include "engine/util.h"

#include "shared/object_flags.h"
#include "town/shop.h"
#include "town/shop/item_menu_cursor_transition_g00601.h"
#include "engine/graphics.h"
#include "town/shop/item.h"
#include "town/shop/item_menu_display_lifecycle_g00607.h"


#include "engine/node/registration.h"

/* Allocates menu display entries, copies the default vector, and shares it among the entries on success. */
static s32 load_item_menu_display_resource(ItemMenuTransition *transition, s32 entry_count) {
    s32 success = 0;
    ItemMenuPart **parts = rebuild_pointer_pool(transition->allocations, entry_count, 8);

    transition->parts = parts;
    if (parts != 0) {
        transition->part_vector.words.rotation_xy = display_vector_defaults.rotation_xy;
        transition->part_vector.words.rotation_z_offset_x = display_vector_defaults.rotation_z_offset_x;
        transition->part_vector.words.offset_yz = display_vector_defaults.offset_yz;
        set_menu_part_vectors(parts, &transition->part_vector, 0x1A);
        success = 1;
    }
    return success;
}

/* Creates a linked item menu display at the requested position and cleans up if resource loading fails. */
ObjectNodeHeader *create_item_menu_child_at_position(ObjectNodeHeader *parent, s32 x, s32 y, s32 display_config,
                    s32 entry_count, u8 *entry_ids)
{
    ObjectNodeHeader *object;
    ItemMenuTransition *payload;

    object = allocate_list_node(0, &parent->next);
    if (object != 0) {
        payload = NODE_BODY(object);
        if (load_item_menu_display_resource(payload, 0x1A) != 0) {
            object->sprite = (SpriteFrameState *)&payload->position_links;
            payload->position_links.next = link_item_menu_display_entries(payload->parts);
            initialize_item_menu_list_display(payload, parent, display_config, entry_count, x, y, entry_ids);
            register_node(object, draw_tinted_node_sprites_scratch);
            object->update_callback = advance_item_menu_object_animation;
        } else {
            release_null_terminated_entries(payload->allocations);
            object->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            object = 0;
        }
    }
    return object;
}
