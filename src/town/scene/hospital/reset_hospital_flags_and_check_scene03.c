#include "script_symbols.h"
#include "common.h"
#include "town/scene.h"
#include "town/player/state.h"

/* Clear F_hos_first_cheriru and F_hos_first_hush, then return whether Fr_cheriru_scene03 is set. */
s32 reset_hospital_flags_and_check_scene03(void) {
    clear_script_flag_bit(F_hos_first_cheriru);
    clear_script_flag_bit(F_hos_first_hush);
    return get_script_flag_mask(Fr_cheriru_scene03) != 0;
}
