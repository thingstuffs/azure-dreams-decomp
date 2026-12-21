#include "shared/runtime_dispatch.h"
#include "common.h"
#include "shared/game_work.h"
#include "engine/resource.h"
#include "engine/scene.h"

/*
 * Saves and processes the state byte, then clears pending state and four shared table fields.
 *
 * g_game_work: shared state table; four u32 fields at these offsets are cleared here (declared >8
 * bytes to force %hi/%lo addressing).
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
