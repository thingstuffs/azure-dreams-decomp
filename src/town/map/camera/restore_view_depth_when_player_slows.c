#include "common.h"
#include "engine/resource.h"
#include "town/map.h"
#include "town/map/object_callbacks_api.h"
#include "town/data.h"
#include "town/map/camera.h"


/* When the player's estimated horizontal speed falls below 14 units per tick, restore the target view depth to
 * 0x400 and resume normal view selection. */
void restore_view_depth_when_player_slows(MapSecondaryCallbackState *view_state) {
    ObjectPosition *reference_position = &town_position_reference_state;

    if (estimate_vector_length(reference_position->velocity_x.v, reference_position->velocity_y.v) <= 0xDFFFF) {
        view_state->target_z = 0x400;
        view_state->update_view_target = choose_view_offset_for_player_state;
    }
}
