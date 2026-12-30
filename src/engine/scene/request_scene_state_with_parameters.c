#include "engine/resource.h"
#include "shared/runtime_dispatch.h"
#include "common.h"
#include "slus.h"

/* Forwards a 16-bit notification value and updates four shared state fields. */
void request_scene_state_with_parameters(u16 scene_id, s16 spawn_x, s16 spawn_y, s16 spawn_z, s32 transition_flags) {
    request_scene_dispatch_state(scene_id);
    runtime_dispatch_state.spawn_x = spawn_x;
    runtime_dispatch_state.spawn_y = spawn_y;
    runtime_dispatch_state.spawn_z = spawn_z;
    runtime_dispatch_state.entry_flags = transition_flags;
}
