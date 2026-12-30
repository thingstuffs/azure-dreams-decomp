#include "script_symbols.h"
#include "town/scene/script_hooks.h"
#include "town/scene.h"
#include "town/player/state.h"

/* Calls set_script_flag_bit with F_sbs32_pad12. */
void set_script_flag_sbs32_pad12(void) { set_script_flag_bit(F_sbs32_pad12); }
