#include "slus/map_state.h"
#include "town/scene/map_display_data.h"
#include "slus/town_map_selection_data.h"
#include "shared/game_work.h"
#include "town/scene/resource.h"


/* Sets the camera X rotation to -0x240 for SCENE_PLACE, map 62. */
void set_camera_rotation_for_map_scene(void) {
    GameWork *game_work = &g_game_work;

    if (map_runtime_state.scene_selector == SCENE_PLACE && map_runtime_state.map_index == 62) {
        game_work->view.camera_rotation.parts.camera_rotation_x = -0x240;
    }
}
