#include "script_symbols.h"
#include "common.h"

s32 set_script_flag_bit(s32 flag); /* This file returns the result as an integer; the definition returns nothing. */

/* Calls set_script_flag_bit with ID 0x98F and returns its result. */
s32 set_script_flag_sbs34_pad15(void) {
    return set_script_flag_bit(F_sbs34_pad15);
}
