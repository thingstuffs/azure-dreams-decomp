#include "script_symbols.h"
#include "shared/town_pointees.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"
#include "town/player/state.h"



/* Clears the two first-visit flags, points the scene state at hospital_cherrl_first_visit_default_script unless F_cheril_orei is set, and reserves sequence 0x10 through service slot 0x2F8 (town_seq_reserve). */
s32 reset_hospital_first_visit_flags(void) {
    clear_script_flag_bit(F_hos_first_cheriru);
    clear_script_flag_bit(F_hos_first_hush);
    if (get_script_flag_mask(F_cheril_orei) == 0) {
        town_scene_root->position->default_script = &hospital_cherrl_first_visit_default_script;
    }
    town_scene_root->services->town_seq_reserve(0x10, 0x200);
    return 0;
}
