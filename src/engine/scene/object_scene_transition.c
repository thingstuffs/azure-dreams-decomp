/* Load and render the object scene, fading in on entry and out on a transition request. */
#include "engine/scene/timed_scene_transition.h"
#include "shared/runtime_dispatch.h"
#include "engine/graphics.h"
#include "engine/resource.h"
#include "engine/scene.h"

s16 secondary_transition_slot_index = 0;

/* Loads the current entry's images and files and runs its setup callbacks. If one asks for a new scene, switches to it;
 * else fades in and draws.
 */
void load_object_scene_dispatch_resources(void)
{
    struct SlotTransitionState *dispatch;

    gpu_scratch_write_pointer = gpu_scratch_buffer_base;
    update_controller_buttons_and_triggers();

    dispatch = &runtime_dispatch_state;
    upload_dispatch_entry_images(dispatch->current_entry);
    upload_dispatch_entry_vram_rows(dispatch->current_entry);
    load_dispatch_entry_files(dispatch->current_entry);
    if (run_dispatch_entry_callbacks(dispatch->current_entry)) {
        save_previous_scene_and_load_next();
    } else {
        secondary_transition_slot_index = reserve_transition_slot(SCREEN_FADE_IN, 8);
        runtime_dispatch_state.status_flags &= ~SCENE_IS_LOADING;
        set_scene_phase_callback(render_object_scene_until_slot_idle);
    }
}

/* Render the object scene and start watching for a transition request once the fade slot is free. */
void render_object_scene_until_slot_idle(void) {
    render_object_scene_frame();
    if (runtime_transition_slots[secondary_transition_slot_index].type == SCREEN_FADE_FREE) {
        set_scene_phase_callback(render_object_scene_until_fade_out_requested);
    }
}

/*
 * Draws the object scene until a transition is requested, then starts a fade out; until then watches the reset button
 * hold.
 */
void render_object_scene_until_fade_out_requested(void) {
    render_object_scene_frame();
    if (runtime_dispatch_state.transition_requested != 0) {
        secondary_transition_slot_index = reserve_transition_slot(SCREEN_FADE_OUT, 8);
        set_scene_phase_callback(finish_object_scene_when_slot_idle);
    } else {
        reset_to_title_on_select_start_hold();
    }
}

/* Updates the frame, then sets bit 0 and calls save_previous_scene_and_load_next if the current slot is unflagged. */
void finish_object_scene_when_slot_idle(void) {
    render_object_scene_frame();
    if (runtime_transition_slots[secondary_transition_slot_index].type == SCREEN_FADE_FREE) {
        runtime_dispatch_state.status_flags |= SCENE_IS_LOADING;
        save_previous_scene_and_load_next();
    }
}
