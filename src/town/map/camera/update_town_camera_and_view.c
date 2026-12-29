#include "slus/map_state.h"
#include "town/map/camera.h"
#include "town/map/wide_culling_data.h"
#include "town/map.h"
#include "town/data.h"


/* Run the camera and view offset callbacks, then update brightness. Outside SCENE_PLACE, enable wide culling when
 * the view's Y is below 0x600 and disable it otherwise. */
void update_town_camera_and_view(void)
{
    TownCameraState *camera;
    MapSecondaryCallbackState *view_state;
    TownCameraCallback callback;

    camera = &town_camera_chase_state;
    view_state = &town_secondary_callback_state;

    callback = camera->select_target;
    if (callback != NULL) {
        callback(camera);
    }
    if (view_state->update_view_target != NULL) {
        view_state->update_view_target(view_state);
    }
    if (camera->track_target != NULL) {
        camera->track_target(camera);
    }
    if (view_state->update_coordinates != NULL) {
        view_state->update_coordinates(view_state);
    }

    update_view_gray_level();
    if (map_runtime_state.scene_selector != SCENE_PLACE) {
        if ((town_view_triplet_source->y >> 16) < 0x600) {
            map_wide_culling[0] = 1;
            return;
        }
        map_wide_culling[0] = 0;
    }
}
