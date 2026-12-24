#include "common.h"

#include "engine/movie.h"

/* Zero the requested number of 32-bit words. */
void zero_word_buffer(s32 *words, s32 count) {
    s32 i;

    for (i = count; i > 0; i--) {
        *words++ = 0;
    }
}
