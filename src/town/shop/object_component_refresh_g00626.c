/* Refresh paired object components and their high flags. */
#include "town/shop/object_component_refresh_g00626.h"
#include "engine/item.h"
#include "shared/object_flags.h"
#include "town/shop.h"

/* Flags both referenced objects for removal in each of five paired entries from the owner table. */
void release_paired_entry_objects(StorageMenuObject *owner) {
    s32 entry_index;

    for (entry_index = 0; entry_index < 5; entry_index++) {
        flag_optional_object_for_removal(owner->parts[entry_index + 6]->handler);
        flag_optional_object_for_removal(owner->parts[entry_index + 18]->handler);
    }
}

/* Closes the storage item menu: marks its row objects, its allocations and the menu itself for removal. Does nothing
 * for a null node. */
void release_storage_item_menu(ObjectNodeHeader *object)
{
    StorageMenuObject *menu;
    u16 object_flags;
    s32 global_flags;

    if (object != 0) {
        menu = NODE_BODY(object);
        release_paired_entry_objects(menu);
        release_null_terminated_entries(menu->allocations);
        object_flags = object->flags | NODE_REMOVE;
        global_flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
        object->flags = object_flags;
        object_flag_block.flags = global_flags;
    }
}
