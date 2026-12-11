#include "common.h"
#include "engine/text.h"
#include "slus/data.h"
#include "shared/sprite_part_command.h"

/* Flags table indexed by a full byte value (0-255); bit 0x10/0x20 => "range A",
   bit 0x40 => "range B", bit 0x80 => "range C" encoding selector. */
extern u8 glyph_code_flags[];
/* Pre-packed word table, one s32 per byte-index, used for the "range C" case. */

/* Sets a glyph entry's texture rectangle (u0, v0, width, height) from a code using its table-selected encoding:
 * four computed bytes, or in the word case the four bytes as one packed word. build_positioned_text_glyphs passes the
 * glyph entry it is filling (a textured part command). */
void *decode_glyph_fields(void *record_ptr, s32 code)
{
    SpritePartTexture *record = record_ptr;
    u8 code_index = (u8)code;
    u8 *flags_entry = glyph_code_flags + code_index;
    u8 flags = *flags_entry;
    s32 field_value;

    if (flags & 0x30) {
        field_value = (code & 0xF) << 3;
        record->u0 = field_value;
        field_value = (u32)(code & 0x70) >> 1;
        record->v0 = field_value;
        record->width = 8;
        record->height = 8;
    } else if (flags & 0x40) {
        field_value = (code & 0xF) << 3;
        record->u0 = field_value;
        field_value = (code & 0xF0) - 0x60;
        record->v0 = field_value;
        record->width = 8;
        record->height = 8;
    } else if (flags & 0x80) {
        *(s32 *)&record->u0 = glyph_code_values[code_index];
    }

    return record;
}
