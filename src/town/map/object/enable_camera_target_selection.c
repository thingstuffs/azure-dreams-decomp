#include "town/map/camera.h"
#include "engine/script.h"
#include "town/map/object.h"
#include "town/map.h"

/* Switch to the target selector when the script controller is active. */
void enable_camera_target_selection(TownCameraState *camera) {
    if (is_runtime_script_or_map_change_pending() != 0) {
        camera->select_target = select_camera_target;
    }
}
