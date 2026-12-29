#include "town/map/camera.h"
#include "town/map.h"
#include "town/map/state.h"
#include "town/data.h"

/* Set up the town chase camera and the secondary view, then clear the command that changes the view brightness. */
void initialize_town_camera_states(void) {
    MapSecondaryCallbackState *view_state = &town_secondary_callback_state;

    init_town_camera_chase_state(&town_camera_chase_state);
    initialize_secondary_view_state(view_state);
    clear_view_gray_command();
}
