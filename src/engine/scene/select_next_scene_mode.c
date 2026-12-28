#include "shared/runtime_dispatch.h"
#include "common.h"
#include "engine/resource.h"
#include "slus/data.h"
#include "engine/graphics/image_scratch.h"

#include "engine/scene.h"

/* Selects the next mode, clears transient state, and dispatches mode setup. */
void select_and_load_startup_scene(void)
{
    RuntimeDispatchState *state_ptr = &runtime_dispatch_state;
    RuntimeDispatchState *reset_state;
    u8 *buffer_base;
    s32 buffer_size;
    s32 next_mode;
    u8 flags;

    buffer_size = 0x38000;
    buffer_base = gpu_scratch_buffer_base;
    gpu_scratch_ring_size = buffer_size;
    gpu_scratch_write_pointer = buffer_base;
    flags = state_ptr->current_entry;
    if (flags != 0) {
        next_mode = SCENE_TITLE;
    } else {
        gpu_scratch_buffer_base = gpu_scratch_ring_buffer;
        load_dispatch_entry_files(0);
        queue_mode_selected_resource_table();
        next_mode = read_combined_controller_buttons(0);
        if (next_mode != 0) {
            next_mode = SCENE_TITLE;
        } else {
            next_mode = SCENE_BOOT_MOVIE;
        }
    }
    state_ptr->current_entry = next_mode;
    reset_state = &runtime_dispatch_state;
    buffer_size = reset_state->current_entry;
    flags = reset_state->control_flags;
    reset_state->field_D = 0;
    reset_state->field_C = 0;
    reset_state->previous_entry = 0;
    reset_state->control_flags = flags & (0xFF & ~(SCENE_RESET_LOCKED | SCENE_LOOP_ENDS));
    load_scene_resource_group(buffer_size);
}
