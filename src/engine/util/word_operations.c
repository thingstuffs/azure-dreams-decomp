/* Clear or swap 32-bit words, or copy them from low to high addresses. */
#include "common.h"
#include "slus.h"

/* Write zero to count consecutive 32-bit words starting at dst. */
void zero_words(void *dst, s32 count) {
    s32 *word = dst;

    while (count != 0) {
        *word = 0;
        count--;
        word++;
    }
}

void copy_words_forward(void *dst, const void *src, int count) {
    s32 *to = dst;
    const s32 *from = src;

    while (count != 0) {
        *to = *from;
        from++;
        count--;
        to++;
    }
}

/* Swap two words. */
void swap_int_values(int *left, int *right) {
    int saved = *left;
    *left = *right;
    *right = saved;
}
