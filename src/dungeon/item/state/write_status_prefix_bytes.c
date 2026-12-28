#include "common.h"
#include "dungeon/item/state.h"

/* Writes the bytes 0x12, 0x10, and 0, then returns the next output position. */
u8 *append_sixteen_frame_wait(u8 *dst) {
    *dst = 0x12;
    dst++;
    *dst = 0x10;
    dst++;
    *dst = 0;
    return dst + 1;
}
