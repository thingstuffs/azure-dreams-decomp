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
#include "town/shop/storage_command_display_setup.h"
#include "town/shop/object.h"
#include "town/shop/state.h"
#include "town/shop.h"
#include "dungeon/hud/display_setup.h"

ObjectNodeHeader *create_storage_command_menu(ObjectNodeHeader *owner) {
    ObjectNodeHeader *object;
    StorageMenuObject *menu;
    object = alloc_flagged_object_node(0);
    menu = NODE_BODY(object);
    if (object != NULL) {
        if (try_alloc_storage_command_menu_resources(menu, 33) != 0) {
            object->sprite = &menu->links;
            menu->links.next = link_storage_command_menu_parts(menu->parts);
            init_storage_command_menu(menu, owner);
            register_node(object, draw_tinted_node_sprites_scratch);
            return object;
        }
        release_null_terminated_entries(menu->allocations);
        object->flags |= NODE_REMOVE;
        object = NULL;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    return object;
}
