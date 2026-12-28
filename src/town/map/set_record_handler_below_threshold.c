#include "common.h"
#include "engine/resource.h"
#include "town/map.h"
#include "town/map/object_callbacks_api.h"
#include "town/data.h"
#include "town/map/camera.h"


/* Set the record parameter and handler when the global value check is below 0xE0000. */
void restore_view_depth_when_player_slows(MapSecondaryCallbackState *state) {
    ObjectPosition *base = &town_position_reference_state;

    if (estimate_vector_length(base->velocity_x.v, base->velocity_y.v) <= 0xDFFFF) {
        state->target_z = 0x400;
        state->update_view_target = choose_view_offset_for_player_state;
    }
}
