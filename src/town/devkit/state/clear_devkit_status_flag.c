#include "common.h"
#include "town/devkit.h"

/* Clears bit 30 in the global state's flags and returns the supplied value. */
s32 clear_devkit_status_flag(s32 result) {
    devkit_flag_state->input_flags &= ~0x40000000;
    return result;
}
