/* Set the scene update callback or load the next scene and then clear the view callbacks. */
#include "shared/runtime_dispatch.h"
#include "common.h"
#include "shared/game_work.h"
#include "engine/resource.h"
#include "engine/scene.h"
#include "slus.h"

/* Stores the next callback in runtime_dispatch_state and clears its two phase flag bytes. */
void set_scene_phase_callback(SceneUpdateCallback update) {
    RuntimeDispatchState *dispatch = &runtime_dispatch_state;

    dispatch->update = update;
    dispatch->field_D = 0;
    dispatch->field_C = 0;
}

/* Save the current scene index as an unsigned byte. Make the next scene current, load its resources and clear the
 * view callbacks. */
void save_previous_scene_and_load_next(void) {
    runtime_dispatch_state.previous_entry = runtime_dispatch_state.current_entry;
    load_scene_resource_and_clear_views();
}

/*
 * Makes the next dispatch entry current, loads its resource group and clears the transition request and view
 * callbacks.
 */
void load_scene_resource_and_clear_views(void) {
    u8 entry_index = runtime_dispatch_state.next_entry;

    runtime_dispatch_state.current_entry = entry_index;
    load_scene_resource_group(entry_index);

    runtime_dispatch_state.transition_requested = 0;
    runtime_dispatch_state.next_entry = 0;

    g_game_work.view.slot[VIEW_SLOT_ROTATION].callback = NULL;
    g_game_work.view.slot[VIEW_SLOT_ROTATION_QUEUED].callback = NULL;
    g_game_work.view.slot[VIEW_SLOT_POSITION].callback = NULL;
    g_game_work.view.slot[VIEW_SLOT_POSITION_QUEUED].callback = NULL;
}
