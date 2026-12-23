#include "town/scene/word_spans.h"
#include "common.h"
#include "town/scene.h"

/* Copies count integers from src to dst in forward order. */
void copy_forward_word_span(void *dst, void *src, int count) {
    int *to = dst;
    int *from = src;

    while (count != 0) {
        *to++ = *from++;
        count--;
    }
}
