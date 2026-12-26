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
void select_title_object_handler(MapSecondaryCallbackState *obj)
{
    ObjectNodeHeader *context = &scene_object_list_anchor;
    TownPlayerRecord *player = NODE_BODY(context);

    if ((context->update_callback == update_effect_record_and_dispatch) &&
        ((player->action_callback == update_actor_movement_and_actions) ||
         (player->action_callback == update_object_view_transition))) {
        obj->current_y = 0x80;
        obj->current_z = 0x300;
        obj->select_title = set_fallback_record_handler;
        return;
    }

    if ((estimate_vector_length(town_position_reference_state.velocity_x.v,
                       town_position_reference_state.velocity_y.v) > 0xDFFFF) &&
        (map_runtime_state.scene_selector != SCENE_PLACE)) {
        obj->current_z = 0x448;
        obj->select_title = set_record_handler_below_threshold;
        return;
    }

    if (service_script_controller() != 0) {
        if (map_runtime_state.scene_selector == SCENE_PLACE && map_runtime_state.map_index == 56) {
            obj->current_z = 0x448;
        } else {
            obj->current_z = 0x380;
        }
        obj->select_title = select_title_handler_when_script_idle;
    }
}
