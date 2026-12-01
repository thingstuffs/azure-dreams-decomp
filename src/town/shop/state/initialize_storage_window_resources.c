#include "common.h"
#include "shared/menu_display.h"
#include "engine/sprite.h"
#include "engine/texture.h"
#include "engine/util.h"
#include "town/shop/state.h"

typedef struct S_800B44F0_0 {
    u8 pad_00[0x20];
    s32 unk_20;
    u8 pad_24[0x1C];
    s32 unk_40;
    s32 unk_44;
    s32 unk_48;
    u8 pad_4C[0x10];
    s32 unk_5C;
} S_800B44F0_0;   /* arg0 in initialize_storage_window_resources */


/* Initializes state data, applies defaults, and reports initialization success. */
s32 initialize_storage_window_resources(void *state_arg, s32 input)
{
    S_800B44F0_0 *state = state_arg;
    DisplayPositionWords *defaults;
    s32 *state_data;
    s32 setup_result;
    void *init_result;
    s32 success;

    success = 0;
    state_data = state_arg + 0x60;
    setup_result = rebuild_pointer_pool(state_data, input, 0xC);
    state->unk_5C = setup_result;
    if (setup_result != 0) {
        defaults = &display_vector_defaults;
        state->unk_40 = display_vector_defaults.unk0;
        state->unk_44 = defaults->unk4;
        state->unk_48 = defaults->unk8;
        set_menu_part_vectors(state->unk_5C, state_arg + 0x40, 0x21);
        init_result = append_allocated_node_body(state_data, 0xC);
        success = init_result != 0;
        state->unk_20 = (unsigned long)init_result;
    }
    return success;
}
