#include "slus/map_state.h"
#include "town/map/camera.h"
#include "town/map/wide_culling_data.h"
#include "town/map.h"
#include "town/data.h"


/* Runs the callbacks of the town camera and the view brightness; outside SCENE_PLACE sets map_wide_culling while the
 * view's Y is below 0x600. */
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
