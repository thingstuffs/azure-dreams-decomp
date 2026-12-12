#include "common.h"
#include "dungeon/item.h"

/* Writes bytes 0x81 and 0x21 and returns the next output position. */
u8 *write_fullwidth_prefix_bytes(u8 *out) {
    *out++ = 0x81;
    *out++ = 0x21;
    return out;
}
