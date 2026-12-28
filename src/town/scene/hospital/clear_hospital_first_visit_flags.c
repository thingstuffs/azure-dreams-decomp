#include "script_symbols.h"
#include "common.h"
#include "town/scene.h"
#include "town/player/state.h"

/* Clears F_hos_first_cheriru and F_hos_first_hush, then returns 0. */
s32 clear_hospital_first_visit_flags(void) {
    clear_script_flag_bit(F_hos_first_cheriru);
    clear_script_flag_bit(F_hos_first_hush);
    return 0;
}
