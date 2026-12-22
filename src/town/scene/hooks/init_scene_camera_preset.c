#include "town/data.h"
#include "modules/town_ovl_629100.h"

void init_scene_camera_preset(void) {
    void (*firstCallback)(int);

    firstCallback = town_scene_root->services->callback_28C;
    camera_preset_active_object_sets[0] = camera_preset_object_sets;
    firstCallback(1);
    town_scene_root->services->callback_290(1);
}
