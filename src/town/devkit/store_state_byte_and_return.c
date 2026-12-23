#include "common.h"
#include "town/devkit.h"

/* Writes back the state byte at offset 0x0E and returns the input value. */
s32 store_state_byte_and_return(s32 value) {
    devkit_state_block_pointer->status = devkit_state_block_pointer->status;
    return value;
}
