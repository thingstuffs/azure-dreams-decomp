#include "common.h"
#include "town/devkit.h"

/* Writes the devkit state block's status back unchanged and returns the value passed in. */
s32 store_state_byte_and_return(s32 value) {
    devkit_state_block_pointer->status = devkit_state_block_pointer->status;
    return value;
}
