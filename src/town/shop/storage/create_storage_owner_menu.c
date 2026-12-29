#include "town/shop/storage_menu.h"
#include "engine/graphics.h"
#include "shared/object_flags.h"
#include "engine/item.h"
#include "engine/node.h"
#include "engine/resource.h"
#include "engine/text.h"
#include "engine/texture.h"
#include "engine/util.h"
#include "slus.h"
#include "town.h"
#include "town/person.h"
#include "town/person/four_slot_object_owner_g00628.h"
#include "town/shop/object.h"
#include "town/shop/state.h"
#include "town/shop.h"
#include "dungeon/menu/object_table_initialization_g00375.h"

ObjectNodeHeader *create_storage_owner_menu(ObjectNodeHeader *owner) {
    ObjectNodeHeader *object;
    StorageMenuObject *menu;
    object = allocate_flagged_object_node(0);
    menu = NODE_BODY(object);
    if (object != 0) {
        if (initialize_storage_menu_resources(menu, 41) != 0) {
            object->sprite = &menu->links;
            menu->links.next = link_storage_owner_menu_parts(menu->parts);
            initialize_storage_owner_menu_display(menu, owner);
            register_node(object, draw_tinted_node_sprites_scratch);
            return object;
        }
        release_null_terminated_entries(menu->allocations);
        object->flags |= NODE_REMOVE;
        object = 0;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    return object;
}
