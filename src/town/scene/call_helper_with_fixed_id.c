#include "town/scene/call_helper_with_fixed_id.h"

void set_d_80017b3c_and_invoke_callback_28c(void) {
    scene_callback_28c_active_sets = &scene_callback_28c_set_data;
    town_scene_root->services->callback_28C(2);
}
