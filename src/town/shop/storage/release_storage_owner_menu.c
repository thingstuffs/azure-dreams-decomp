#include "town/shop/item.h"
#include "common.h"
#include "shared/object_flags.h"
#include "engine/item.h"
#include "engine/resource.h"
#include "town/shop/state.h"
#include "town/shop/storage_menu.h"

/* Releases display entries and linked resources, then marks the object and global list for cleanup. */
#include "town/menu/storage/item_transfer_menu.h"

void release_storage_owner_menu(ObjectNodeHeader *object) {
    StorageMenuObject *menu;
    u16 objectFlags;
    s32 globalFlags;

    if (object != NULL) {
        menu = NODE_BODY(object);
        release_null_terminated_entries(menu->allocations);
        flag_object_for_removal(menu->strips);
        clear_item_menu_entry_groups_c(menu->parts);
        objectFlags = object->flags | NODE_REMOVE;
        globalFlags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
        object->flags = objectFlags;
        object_flag_block.flags = globalFlags;
    }
}
