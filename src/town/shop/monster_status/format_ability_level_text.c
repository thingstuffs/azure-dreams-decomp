#include "common.h"
#include "engine/text.h"
#include "engine/util.h"
#include "town/shop.h"

/* Format the ability level in a two-character field after a space, append 0x0A and 0x6F and convert the digits to
 * small glyphs. */
void *format_ability_level_text(s32 ability_level, u8 *outputBuffer) {
    u8 *payload;

    payload = outputBuffer + 1;
    outputBuffer[0] = 0x20;
    format_int_space_padded(ability_level, 2, payload);
    outputBuffer[3] = 0xA;
    outputBuffer[4] = 0x6F;
    outputBuffer[5] = 0;
    convert_string_digits_to_small_glyphs(payload);
    return outputBuffer;
}
