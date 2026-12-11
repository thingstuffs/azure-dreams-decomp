#include "common.h"
#include "engine/item.h"
#include "engine/text.h"
#include "shared/sprite_part_command.h"

/* single-field struct forced to alignment 1 so the compiler emits lwl/lwr + swl/swr
   (unaligned word load/store) instead of a plain lw/sw for this copy */
typedef struct { u32 v; } __attribute__((packed)) S_8004E21C_UA32;

/* Decodes the item code's glyph into a scratch glyph entry and copies its texture rectangle (four bytes) to dest;
 * returns dest. */
void *decode_glyph_rectangle(void *dest, u8 item_code)
{
    SpritePartTexture decoded;

    decode_glyph_fields(&decoded, item_code);
    *(S_8004E21C_UA32 *)dest = *(S_8004E21C_UA32 *)&decoded.u0;
    return dest;
}
