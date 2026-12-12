#include "common.h"
#include "town/devkit.h"

/* Clears bit 30 in the global state's flags and returns the supplied value. */
s32 clear_devkit_status_flag(s32 result) {
    DevkitFlagState *state;

    state = *(void **)0x80701968;
    state->input_flags = (s32) (state->input_flags & 0xBFFFFFFF);
    return result;
}
