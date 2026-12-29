#include "town/data.h"
#include "script_symbols.h"
#include "town/scene/event/cherrl_script_data.h"
#include "town/scene/event.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/state.h"

#include "town/scene/object.h"

/* Install Cherrl's object sets and choose the dummy flags by naming status. Before naming, install the pre-name
 * script. Set F_kangofu to the inverse of Fp_cheriru_kangofu. */
void update_cheril_door_and_nurse_flags(void) {
    cherrl_house_active_sets = cherrl_house_object_set_data;
    set_script_flag_bit(F_sb24_door_dummy);
    clear_script_flag_bit(F_sb24_nd_dummy0);

    if (get_script_flag_mask(Ft_name_to_cheril) == 0) {
        clear_script_flag_bit(F_sb24_door_dummy);
        set_script_flag_bit(F_sb24_nd_dummy0);
        town_scene_root->position->default_script = cherrl_house_pre_name_default_script;
    }

    if (get_script_flag_mask(Fp_cheriru_kangofu) != 0) {
        clear_script_flag_bit(F_kangofu);
        return;
    }

    set_script_flag_bit(F_kangofu);
}
