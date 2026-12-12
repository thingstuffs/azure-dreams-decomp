#include "common.h"
#include "town/scene/word_spans.h"
#include "shared/game_work.h"
#include "town/scene.h"

/* Copies records through the end marker, patches control fields, and returns the destination end. */
TownSpawnEntry *copy_records_with_control_bits(TownSpawnEntry *dst, TownSpawnEntry *src, s32 control_bits, s32 byte_value)
{
    TownSpawnEntry *field_cursor;
    u32 high_bits;
    TownSpawnEntry *field_ptr;
    u32 byte_bits;
    u32 control_word;
    control_word = (control_bits & 0x3FFF0000) | 0xC0000010;
    field_cursor = dst;
    do {
        copy_forward_word_span((s32 *)dst, (s32 *)src, 5);
        field_ptr = field_cursor;
        dst++;
        if (control_bits != 0) {
            field_ptr->creation_argument = control_word;
        }
        src++;
        {
            u32 packed_word;
            u32 combined_bits;
            high_bits = ((control_bits >> 8) & 0x3F) << 24;
            byte_bits = (byte_value & 0xFF) << 16;
            packed_word = 0xC0000000;
            packed_word |= byte_bits;
            combined_bits = high_bits;
            combined_bits |= packed_word;
            packed_word = combined_bits;
            packed_word |= (u16)field_ptr->callback_id;
            field_ptr->callback_id = packed_word;
        }
        field_cursor++;
    }
    while (src[-1].flags != 0x80);
    return dst;
}
