#include "common.h"
#include "engine/script.h"
#include "town/map/object.h"
#include "shared/object_node.h"
#include "town/map/object_callbacks_api.h"
#include "town/data.h"




/* Once no script runs and no map change is pending, sets the view's target Z to 0x400 and goes back to
 * choose_view_offset_for_player_state. */
void reset_view_depth_when_script_idle(MapSecondaryCallbackState *view_state) {
    if (is_runtime_script_or_map_change_pending() == 0) {
        view_state->target_z = 0x400;
        view_state->update_view_target = choose_view_offset_for_player_state;
    }
}
