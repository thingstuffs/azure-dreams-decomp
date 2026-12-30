#include "common.h"

#include "engine/movie.h"
#include "engine/town.h"
#include "engine/text.h"

/* Writes value as fullwidth decimal digits and returns a pointer to the null terminator. */
char *format_fullwidth_decimal(u32 value, char *out) {
    u8 digits[16];
    u8 *digit = digits;
    s32 digit_count = 0;

    do {
        *digit = value % 10;
        digit_count++;
        value /= 10;
        digit++;
    } while (value != 0);

    digit = reverse_buffer_bytes(digits, digit_count);
    do {
        *out++ = FULLWIDTH_ALNUM_LEAD;
        *out++ = *digit++ + SJIS_DIGIT_ZERO_TRAIL;
        digit_count--;
    } while (digit_count > 0);
    *out = 0;
    return out;
}
