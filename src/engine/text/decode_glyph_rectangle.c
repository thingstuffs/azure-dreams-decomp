#include "common.h"
#include "engine/item.h"
#include "engine/text.h"
#include "shared/sprite_part_command.h"

/* Decode a character into a temporary glyph, copy its four texture rectangle bytes to dest and return dest. */
SpritePartTextureRect *decode_glyph_rectangle(SpritePartTextureRect *dest, u8 glyph_code) {
    SpritePartTexture decoded;

    decode_glyph_fields(&decoded, glyph_code);
    __builtin_memcpy(dest, &decoded.rect, sizeof(decoded.rect));
    return dest;
}
