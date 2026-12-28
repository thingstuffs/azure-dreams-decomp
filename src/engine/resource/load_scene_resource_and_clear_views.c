#include "shared/runtime_dispatch.h"
#include "common.h"
#include "shared/game_work.h"
#include "engine/resource.h"
#include "engine/scene.h"
#include "slus.h"

/* Stores the next callback in runtime_dispatch_state and clears its two phase flag bytes. */
void set_scene_phase_callback(SceneUpdateCallback update) {
    RuntimeDispatchState *state = &runtime_dispatch_state;

    state->update = update;
    state->field_D = 0;
    state->field_C = 0;
}

/*
 * Sign-extends the current dispatch mode into its saved field, then activates the scene resource
 * and clears view callbacks.
 */
void save_previous_scene_and_load_next(void)
{
    runtime_dispatch_state.previous_entry = runtime_dispatch_state.current_entry;
    load_scene_resource_and_clear_views();
}

/*
 * Makes the next dispatch entry current, loads its resource group and clears the transition request and view
 * callbacks.
 */
void load_scene_resource_and_clear_views(void)
{
    u8 state_byte = runtime_dispatch_state.next_entry;

    runtime_dispatch_state.current_entry = state_byte;
    load_scene_resource_group(state_byte);

    runtime_dispatch_state.transition_requested = 0;
    runtime_dispatch_state.next_entry = 0;

    g_game_work.view.slot[2].callback = 0;
    g_game_work.view.slot[3].callback = 0;
    g_game_work.view.slot[0].callback = 0;
    g_game_work.view.slot[1].callback = 0;
}
