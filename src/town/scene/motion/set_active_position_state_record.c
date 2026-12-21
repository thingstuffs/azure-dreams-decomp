#include "modules/town_ovl_3fe0d0_p00.h"
#include "town/scene/motion.h"
#include "town/data.h"

void set_active_position_state_record(void) {
    birth_step_data_slot._0 = &birth_active_position_step_data;
    town_scene_root->position->default_script = &birth_active_position_default_script;
}
