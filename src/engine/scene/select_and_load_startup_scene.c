#include "shared/runtime_dispatch.h"
#include "common.h"
#include "engine/resource.h"
#include "slus/data.h"
#include "engine/graphics/image_scratch.h"

#include "engine/scene.h"

/* Loads the title screen, or the boot movie on the first start when no button is held. */
void select_and_load_startup_scene(void)
{
    RuntimeDispatchState *state_ptr = &runtime_dispatch_state;
    RuntimeDispatchState *reset_state;
    u8 *buffer_base;
    s32 buffer_size;
    s32 entry_index;
    s32 next_entry_or_buttons;
    u8 current_entry;
    u8 dispatch_flags;

    buffer_size = 0x38000;
    buffer_base = gpu_scratch_buffer_base;
    gpu_scratch_ring_size = buffer_size;
    gpu_scratch_write_pointer = buffer_base;
    current_entry = state_ptr->current_entry;
    if (current_entry != 0) {
        next_entry_or_buttons = SCENE_TITLE;
    } else {
        gpu_scratch_buffer_base = gpu_scratch_ring_buffer;
        load_dispatch_entry_files(0);
        queue_mode_selected_resource_table();
        next_entry_or_buttons = read_combined_controller_buttons(0);
        if (next_entry_or_buttons != 0) {
            next_entry_or_buttons = SCENE_TITLE;
        } else {
            next_entry_or_buttons = SCENE_BOOT_MOVIE;
        }
    }
    state_ptr->current_entry = next_entry_or_buttons;
    reset_state = &runtime_dispatch_state;
    entry_index = reset_state->current_entry;
    dispatch_flags = reset_state->control_flags;
    reset_state->field_D = 0;
    reset_state->field_C = 0;
    reset_state->previous_entry = 0;
    reset_state->control_flags = dispatch_flags & (0xFF & ~(SCENE_RESET_LOCKED | SCENE_LOOP_ENDS));
    load_scene_resource_group(entry_index);
}
