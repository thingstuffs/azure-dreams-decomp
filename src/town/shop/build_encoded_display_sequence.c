#include "common.h"
#include "engine/text.h"
#include "engine/util.h"
#include "town/shop.h"

/* Builds and processes a short encoded sequence in the output buffer. */
void *format_ability_level_text(s32 source, u8 *outputBuffer) {
    u8 *payload;

    payload = outputBuffer + 1;
    outputBuffer[0] = 0x20;
    format_int_space_padded(source, 2, payload);
    outputBuffer[3] = 0xA;
    outputBuffer[4] = 0x6F;
    outputBuffer[5] = 0;
    convert_string_digits_to_small_glyphs(payload);
    return outputBuffer;
}
