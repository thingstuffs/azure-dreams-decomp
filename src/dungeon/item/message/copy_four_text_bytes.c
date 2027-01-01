#include "dungeon/item/message.h"

/* Copy four bytes and return the advanced destination pointer. */
void *append_native_call_address(u8 *src, u8 *dst) {
    *dst++ = *src++;
    *dst++ = *src++;
    *dst++ = *src++;
    *dst++ = *src++;
    return dst;
}
