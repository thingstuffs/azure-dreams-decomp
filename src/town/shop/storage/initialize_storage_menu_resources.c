#include "common.h"
#include "shared/menu_display.h"
#include "engine/resource.h"
#include "engine/texture.h"
#include "engine/util.h"
#include "town/shop/object.h"
#include "town/person/four_slot_object_owner_g00628.h"

/* Initializes object resources and defaults, returning whether the auxiliary allocation succeeds. */
s32 initialize_storage_menu_resources(StorageMenuObject *menu, s32 entry_count) {
    DisplayPositionWords *default_values;
    struct StorageMenuStrips *menu_data;
    s32 success = 0;

    if ((menu->parts = rebuild_pointer_pool(menu->allocations, entry_count, 0xC)) != 0) {
        default_values = &display_vector_defaults;
        menu->vector.words.rotation_xy = display_vector_defaults.rotation_xy;
        menu->vector.words.rotation_z_offset_x = default_values->rotation_z_offset_x;
        menu->vector.words.offset_yz = default_values->offset_yz;
        set_menu_part_vectors(menu->parts, &menu->vector, 0x29);
        menu_data = allocate_node_body(0x48);
        success = menu_data != 0;
        menu->strips = menu_data;
    }
    return success;
}
