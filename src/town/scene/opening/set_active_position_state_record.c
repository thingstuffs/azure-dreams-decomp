#include "modules/town_ovl_3fe0d0_p00.h"
#include "town/scene/motion.h"
#include "town/data.h"

void install_birth_step_and_default_script(void) {
    birth_step_data_slot = &birth_active_position_step_data;
    town_scene_root->position->default_script = &birth_active_position_default_script;
}
