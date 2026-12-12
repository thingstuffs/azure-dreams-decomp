#include "common.h"
#include "m2c_compat.h"
#include "town/devkit.h"

/* Writes back the state byte at offset 0x0E and returns the input value. */
s32 store_state_byte_and_return(s32 value) {
    DevkitPageState *state;

    state = *(void **)0xA0700F40;
    state->status = (u8) state->status;
    return value;
}
