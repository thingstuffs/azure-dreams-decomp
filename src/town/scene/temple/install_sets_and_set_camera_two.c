#include "town/scene/temple/install_sets_and_set_camera_two.h"

void install_sets_and_set_camera_two(void) {
    scene_callback_28c_active_sets = scene_callback_28c_set_data;
    town_scene_root->services->p_came_set(2);
}
