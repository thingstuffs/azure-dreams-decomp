#include "common.h"
#include "dungeon/item/state.h"
#include "engine/script/opcodes.h"

/* Writes the bytes 0x12, 0x10, and 0, then returns the next output position. */
u8 *append_sixteen_frame_wait(u8 *dst) {
    *dst = SCRIPT_OP_WAIT_FRAMES;
    dst++;
    *dst = 0x10;
    dst++;
    *dst = 0;
    return dst + 1;
}
