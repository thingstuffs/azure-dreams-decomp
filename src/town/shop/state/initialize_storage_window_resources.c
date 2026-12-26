#include "common.h"
#include "shared/menu_display.h"
#include "engine/sprite.h"
#include "engine/texture.h"
#include "engine/util.h"
#include "town/shop/state.h"
#include "town/shop/storage_menu.h"

/* Initializes state data, applies defaults, and reports initialization success. */
s32 initialize_storage_window_resources(StorageMenuObject *menu, s32 entry_count)
{
    DisplayPositionWords *defaults;
    void **state_data;
    ItemMenuPart **setup_result;
    void *init_result;
    s32 success;

    success = 0;
    state_data = menu->allocations;
    setup_result = rebuild_pointer_pool(state_data, entry_count, 0xC);
    menu->parts = setup_result;
    if (setup_result != 0) {
        defaults = &display_vector_defaults;
        menu->vector.words.rotation_xy = display_vector_defaults.rotation_xy;
        menu->vector.words.rotation_z_offset_x = defaults->rotation_z_offset_x;
        menu->vector.words.offset_yz = defaults->offset_yz;
        set_menu_part_vectors(menu->parts, &menu->vector, 0x21);
        init_result = append_allocated_node_body(state_data, 0xC);
        success = init_result != 0;
        menu->data = init_result;
    }
    return success;
}
