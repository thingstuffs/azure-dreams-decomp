#include "engine/message/data.h"
#include "engine/message.h"
#include "town/map/camera.h"
#include "shared/object_index_slots.h"
#include "shared/object_node.h"
#include "engine/script.h"
#include "town/map/object.h"
#include "town/map.h"

/* Select an override or object position, falling back after nine idle calls. */
void select_camera_target(TownCameraState *camera) {
    ScriptController *controller;
    ObjectNodeHeader *selected;
    ObjectPosition *value;
    u8 state_index;

    if (service_script_controller() != 0) {
        controller = &runtime_script_state;
        if (controller->camera_target_slot != 0) {
            camera->idle_calls = 0;
        }
        value = camera->override_target;
        if (value != 0) {
            camera->target = value;
            return;
        }
        state_index = controller->camera_target_slot;
        if (state_index >= 2 && state_index <= 0x54) {
            selected = object_index_slots[controller->camera_target_slot].object;
            if (selected != 0) {
                camera->target = selected->position;
                return;
            }
        } else if (state_index == 0) {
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
        camera->override_target = 0;
    }
}
