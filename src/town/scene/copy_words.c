#include "common.h"
#include "town/scene.h"

/* Copies count 32-bit words from src to dst. */
void copy_words(void *dst, void *src, s32 count) {
    s32 *to = dst;
    s32 *from = src;

    while (count != 0) {
        *to++ = *from++;
        count--;
    }
}
