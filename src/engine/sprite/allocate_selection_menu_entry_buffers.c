#include "common.h"
#include "engine/menu.h"
#include "engine/sprite.h"
#include "engine/util.h"

typedef struct S_80050AF0 {
    u8 pad_00[0x2C];
    s32 unk2C;
    u8 pad_30[0x68 - 0x30];
    s32 unk68;
    s32 unk6C[3];
} S_80050AF0;

/* Allocates and initializes sub-buffers, returning 1 if all steps succeed. */
s32 allocate_selection_menu_entry_buffers(S_80050AF0 *state, s32 allocation_arg)
{
    s32 *sub_buffers = state->unk6C;
    s32 success = 0;
    void *buffer_address;

    buffer_address = rebuild_pointer_pool(sub_buffers, allocation_arg, 0xC);
    state->unk68 = (unsigned long)buffer_address;
    if (buffer_address != 0) {
        buffer_address = allocate_entry_slots(sub_buffers, 9, 0xC);
        if (buffer_address != 0) {
            assign_menu_object_data_pointers((s32 *)state->unk68, buffer_address);
            buffer_address = append_allocated_node_body(sub_buffers, 0xC);
            success = (buffer_address != 0);
            state->unk2C = (unsigned long)buffer_address;
        }
    }
    return success;
}
