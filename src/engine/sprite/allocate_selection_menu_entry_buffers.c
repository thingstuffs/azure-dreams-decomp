#include "common.h"
#include "engine/menu.h"
#include "engine/sprite.h"
#include "engine/util.h"

/* Allocates and initializes sub-buffers, returning 1 if all steps succeed. */
s32 allocate_selection_menu_entry_buffers(MenuSelectionBody *state, s32 allocation_arg)
{
    s32 *sub_buffers = (s32 *)state->buffers;
    s32 success = 0;
    void *buffer_address;

    buffer_address = rebuild_pointer_pool(sub_buffers, allocation_arg, 0xC);
    state->widgets = buffer_address;
    if (buffer_address != 0) {
        buffer_address = allocate_entry_slots(sub_buffers, 9, 0xC);
        if (buffer_address != 0) {
            assign_menu_object_data_pointers((s32 *)state->widgets, buffer_address);
            buffer_address = append_allocated_node_body(sub_buffers, 0xC);
            success = (buffer_address != 0);
            state->secondary_draw_commands = buffer_address;
        }
    }
    return success;
}
