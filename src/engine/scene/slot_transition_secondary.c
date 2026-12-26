/* Alternate scene resource loading, confirmation waits and runtime-slot completion. */
#include "engine/scene/slot_transition.h"
#include "shared/runtime_dispatch.h"
#include "engine/graphics.h"
#include "engine/resource.h"
#include "engine/scene.h"

s16 secondary_transition_slot_index = 0;

/*
 * Resets the GPU scratch cursor, updates controller input, and loads the selected dispatch
 * resources. Saves the previous scene mode on callback completion, or reserves slot type 5/8 and
 * schedules rendering otherwise.
 */
void load_object_scene_dispatch_resources(void)
{
    struct SlotTransitionState *state;

    gpu_scratch_write_pointer = gpu_scratch_buffer_base;
    update_controller_buttons_and_triggers();

    state = &runtime_dispatch_state;
    upload_dispatch_entry_images(state->current_entry);
    upload_dispatch_entry_vram_rows(state->current_entry);
    load_dispatch_entry_files(state->current_entry);
    if (run_dispatch_entry_callbacks(state->current_entry)) {
        scene_save_previous_mode_and_reset_callbacks();
    } else {
        secondary_transition_slot_index = reserve_transition_slot(SCREEN_FADE_IN, 8);
        runtime_dispatch_state.status_flags &= ~SCENE_IS_LOADING;
        set_scene_phase_callback(render_object_scene_until_slot_idle);
    }
}

/* Renders a scene frame and advances to confirmation once the selected transition slot is free. */
void render_object_scene_until_slot_idle(void) {
    render_object_scene_frame();
    if (runtime_transition_slots[secondary_transition_slot_index].type == SCREEN_FADE_FREE) {
        set_scene_phase_callback(await_object_scene_confirmation);
    }
}

/*
 * Renders a frame, then reserves transition slot type 6/8 and installs the finish phase when
 * signaled; otherwise updates the shoulder-button angle.
 */
void await_object_scene_confirmation(void) {
    render_object_scene_frame();
    if (runtime_dispatch_state.transition_requested != 0) {
        secondary_transition_slot_index = reserve_transition_slot(SCREEN_FADE_OUT, 8);
        set_scene_phase_callback(finish_object_scene_when_slot_idle);
    } else {
        update_reset_button_hold();
    }
}

/* Updates the frame, then sets bit 0 and calls scene_save_previous_mode_and_reset_callbacks if the current slot is unflagged. */
void finish_object_scene_when_slot_idle(void) {
    render_object_scene_frame();
    if (runtime_transition_slots[secondary_transition_slot_index].type == SCREEN_FADE_FREE) {
        runtime_dispatch_state.status_flags |= SCENE_IS_LOADING;
        scene_save_previous_mode_and_reset_callbacks();
    }
}
