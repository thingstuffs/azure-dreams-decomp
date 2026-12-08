/* Refresh paired object components and their high flags. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800B6EE8. */
#include "town/shop/object_component_refresh_g00626.h"
#include "shared/object_flags.h"
#include "town/shop.h"

/* Flags both referenced objects for removal in each of five paired entries from the owner table. */
void release_paired_entry_objects(StorageMenuObject *owner) {
    s32 entry_index;

    entry_index = 0;
    do {
        flag_optional_object_for_removal(owner->parts[entry_index + 6]->handler);
        flag_optional_object_for_removal(owner->parts[entry_index + 18]->handler);
        entry_index++;
    } while (entry_index < 5);
}

/* Updates two object components and sets the object and global high flags. */
void release_storage_item_menu(ObjectNodeHeader *object)
{
    u16 object_flags;
    s32 global_flags;

    if (object != 0) {
        release_paired_entry_objects((StorageMenuObject *)NODE_BODY(object));
        release_null_terminated_entries(((StorageMenuObject *)NODE_BODY(object))->allocations);
        object_flags = object->flags | 0x8000;
        global_flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
        object->flags = object_flags;
        object_flag_block.flags = global_flags;
    }
}
