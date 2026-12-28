#include "slus/map_state.h"
#include "shared/object_node.h"
#include "town/map/object_callbacks_api.h"
#include "slus/town_map_selection_data.h"
#include "common.h"
#include "engine/resource.h"
#include "engine/script.h"
#include "town/map.h"
#include "town/player/effect.h"
#include "town/map/object.h"
#include "town/data.h"

#include "town/map/camera.h"

/* Pick the title-screen object's next handler and timing from the current scene and progress flags. */
void choose_view_offset_for_player_state(MapSecondaryCallbackState *obj)
{
    ObjectNodeHeader *context = &scene_object_list_anchor;
    TownPlayerRecord *player = NODE_BODY(context);

    if ((context->update_callback == update_player_on_bicycle) &&
        ((player->action_callback == update_camera_steered_bicycle) ||
         (player->action_callback == update_object_view_transition))) {
        obj->target_y = 0x80;
        obj->target_z = 0x300;
        obj->update_view_target = restore_view_offset_after_player_action;
        return;
    }

    if ((estimate_vector_length(town_position_reference_state.velocity_x.v,
                       town_position_reference_state.velocity_y.v) > 0xDFFFF) &&
        (map_runtime_state.scene_selector != SCENE_PLACE)) {
        obj->target_z = 0x448;
        obj->update_view_target = restore_view_depth_when_player_slows;
        return;
    }

    if (is_runtime_script_or_map_change_pending() != 0) {
        if (map_runtime_state.scene_selector == SCENE_PLACE && map_runtime_state.map_index == 56) {
            obj->target_z = 0x448;
        } else {
            obj->target_z = 0x380;
        }
        obj->update_view_target = reset_view_depth_when_script_idle;
    }
}
