#include "engine/message/data.h"
#include "engine/message.h"
#include "town/map/camera.h"
#include "shared/object_index_slots.h"
#include "shared/object_node.h"
#include "engine/script.h"
#include "town/map/object.h"
#include "town/map.h"

/* While a script or map change is pending, aims the camera at the override or the script's chosen object, else (at
 * once or after a wait) at the default target. */
void select_camera_target(TownCameraState *camera) {
    ScriptController *controller;
    ObjectNodeHeader *selected;
    ObjectPosition *override_target;
    u8 speaker_id;

    if (is_runtime_script_or_map_change_pending() != 0) {
        controller = &runtime_script_state;
        if (controller->speaker_id != 0) {
            camera->idle_calls = 0;
        }
        override_target = camera->override_target;
        if (override_target != NULL) {
            camera->target = override_target;
            return;
        }
        speaker_id = controller->speaker_id;
        if (speaker_id >= 2 && speaker_id <= 0x54) {
            selected = object_index_slots[controller->speaker_id].node;
            if (selected != NULL) {
                camera->target = selected->position;
                return;
            }
        } else if (speaker_id == 0) {
            camera->idle_calls++;
            if (camera->idle_calls < 9) {
                return;
            }
            camera->idle_calls = 9;
        }
        camera->target = &town_position_reference_state;
        return;
    } else {
        camera->target = &town_position_reference_state;
        camera->select_target = enable_camera_target_selection;
        camera->override_target = NULL;
    }
}
