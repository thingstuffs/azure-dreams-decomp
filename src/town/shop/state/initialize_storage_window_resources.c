#include "common.h"
#include "shared/menu_display.h"
#include "engine/sprite.h"
#include "engine/texture.h"
#include "engine/util.h"
#include "town/shop/state.h"
#include "town/shop/storage_menu.h"

/* Initializes state data, applies defaults, and reports initialization success. */
s32 initialize_storage_window_resources(StorageMenuObject *menu, s32 input)
{
    DisplayPositionWords *defaults;
    s32 *state_data;
    ItemMenuPart **setup_result;
    void *init_result;
    s32 success;

    success = 0;
    state_data = (s32 *)&menu->allocations[0];
    setup_result = (ItemMenuPart **)rebuild_pointer_pool(state_data, input, 0xC);
    menu->parts = setup_result;
    if (setup_result != 0) {
        defaults = &display_vector_defaults;
        menu->vector.words.unk0 = display_vector_defaults.unk0;
        menu->vector.words.unk4 = defaults->unk4;
        menu->vector.words.unk8 = defaults->unk8;
        set_menu_part_vectors(menu->parts, &menu->vector, 0x21);
        init_result = append_allocated_node_body(state_data, 0xC);
        success = init_result != 0;
        menu->data = init_result;
    }
    return success;
}
