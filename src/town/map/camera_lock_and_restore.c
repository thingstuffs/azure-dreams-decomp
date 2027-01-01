/* Saves and clears the town camera's target selection and tracking functions, and puts them back. */
#include "town/map/camera_lock_and_restore.h"
#include "town/map.h"

/* tcame_lock: Save and clear the two camera lock values. */
void tcame_lock(void) {
    TownCameraCallback select_target;
    TownCameraCallback track_target;

    select_target = town_camera_chase_state.select_target;
    track_target = town_camera_chase_state.track_target;
    town_camera_chase_state.select_target = NULL;
    town_camera_chase_state.track_target = NULL;
    saved_camera_callbacks.select_target = select_target;
    saved_camera_callbacks.track_target = track_target;
}

/* tcame_return: gives the town camera back its saved target selection and tracking functions. */
void tcame_return(void) {
    town_camera_chase_state.select_target = saved_camera_callbacks.select_target;
    town_camera_chase_state.track_target = saved_camera_callbacks.track_target;
}

/* tcame_return_plus: return the camera and clear its secondary state word. */
void tcame_return_plus(void) {
    TownCameraState *camera_state = &town_camera_chase_state;

    tcame_return();

    camera_state->previous_target = NULL;
}
