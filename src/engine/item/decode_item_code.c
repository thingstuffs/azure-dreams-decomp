#include "common.h"
#include "engine/item.h"
#include "engine/text.h"
#include "shared/sprite_part_command.h"

/* Decodes the item code's glyph into a scratch glyph entry and copies its texture rectangle (four bytes) to dest;
 * returns dest. */
void *decode_glyph_rectangle(void *dest, u8 glyph_code)
{
    SpritePartTexture decoded;

    decode_glyph_fields(&decoded, glyph_code);
    __builtin_memcpy(dest, &decoded.u0, sizeof(u32));
    return dest;
}
