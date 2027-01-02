#include "common.h"
#include "shared/menu_display.h"
#include "engine/sprite.h"
#include "engine/texture.h"
#include "engine/util.h"
#include "town/shop/state.h"
#include "town/shop/storage_menu.h"

/* Builds the storage menu's parts with the default vector and allocates its data block. Returns 1 if both succeed. */
s32 try_alloc_storage_command_menu_resources(StorageMenuObject *menu, s32 entry_count) {
    DisplayPositionWords *defaults;
    void **allocations;
    ItemMenuPart **parts;
    struct StorageMenuStrips *menu_data;
    s32 success;

    success = 0;
    allocations = menu->allocations;
    parts = rebuild_pointer_pool(allocations, entry_count, 0xC);
    menu->parts = parts;
    if (parts != NULL) {
        defaults = &display_vector_defaults;
        menu->vector.words.rotation_xy = display_vector_defaults.rotation_xy;
        menu->vector.words.rotation_z_offset_x = defaults->rotation_z_offset_x;
        menu->vector.words.offset_yz = defaults->offset_yz;
        set_menu_part_vectors(menu->parts, &menu->vector, 0x21);
        menu_data = append_allocated_node_body(allocations, 0xC);
        success = menu_data != NULL;
        menu->strips = menu_data;
    }
    return success;
}
