/* Load the scene, wait for fade-in, then handle a transition request and switch scenes after the fade slot clears. */
#include "engine/scene/timed_scene_transition.h"
#include "shared/runtime_dispatch.h"
#include "engine/graphics.h"
#include "engine/resource.h"
#include "engine/scene.h"

s16 transition_runtime_slot_index = 0;

/* Loads the current entry's images and files and runs its callbacks; then ends the scene if they ask for it, else
 * fades in. */
void load_scene_dispatch_resources(void)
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
        runtime_dispatch_state.status_flags &= ~SCENE_IS_LOADING;
        transition_runtime_slot_index = reserve_transition_slot(SCREEN_FADE_IN, 8);
        set_scene_phase_callback(render_scene_until_slot_idle);
    }
}

/* Runs the state update and registers the next callback when the current slot becomes inactive. */
void render_scene_until_slot_idle(void)
{
    render_scene_frame_with_timing();
    if (runtime_transition_slots[transition_runtime_slot_index].type == SCREEN_FADE_FREE) {
        set_scene_phase_callback(render_scene_until_fade_out_requested);
    }
}

/* Draws the scene until a transition is requested, then starts a fade out if the slot is free and waits for it. */
void render_scene_until_fade_out_requested(void)
{
    render_scene_frame_with_timing();
    if (runtime_dispatch_state.transition_requested != 0) {
        if (runtime_transition_slots[transition_runtime_slot_index].type == SCREEN_FADE_FREE) {
            transition_runtime_slot_index = reserve_transition_slot(SCREEN_FADE_OUT, 8);
        }
        set_scene_phase_callback(finish_scene_when_slot_idle);
    } else {
        reset_to_title_on_select_start_hold();
    }
}

/* Runs the state update, then marks the scene as loading and invokes save_previous_scene_and_load_next when the current slot is inactive. */
void finish_scene_when_slot_idle(void)
{
    render_scene_frame_with_timing();
    if (runtime_transition_slots[transition_runtime_slot_index].type == SCREEN_FADE_FREE) {
        runtime_dispatch_state.status_flags |= SCENE_IS_LOADING;
        save_previous_scene_and_load_next();
    }
}
