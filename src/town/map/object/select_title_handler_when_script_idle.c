#include "common.h"
#include "engine/script.h"
#include "town/map/object.h"
#include "shared/object_node.h"
#include "town/map/object_callbacks_api.h"
#include "town/data.h"




/* Initialize the object value and handler when is_runtime_script_or_map_change_pending returns zero. */
void reset_view_depth_when_script_idle(MapSecondaryCallbackState *state) {
    if (is_runtime_script_or_map_change_pending() == 0) {
        state->target_z = 0x400;
        state->update_view_target = choose_view_offset_for_player_state;
    }
}
