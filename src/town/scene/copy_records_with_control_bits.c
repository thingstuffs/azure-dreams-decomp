#include "common.h"
#include "town/scene/word_spans.h"
#include "shared/game_work.h"
#include "town/scene.h"

/* Copies records through the end marker, patches control fields, and returns the destination end. */
TownSpawnEntry *copy_records_with_control_bits(TownSpawnEntry *dst, TownSpawnEntry *src, s32 control_bits, s32 byte_value)
{
    TownSpawnEntry *record = dst;
    u32 group_bits;
    u32 callback_id;

    do {
        copy_forward_word_span(dst, src, 5);
        dst++;
        if (control_bits != 0) {
            record->creation_argument = (control_bits & 0x3FFF0000) | 0xC0000010;
        }
        src++;
        group_bits = ((control_bits >> 8) & 0x3F) << 24;
        callback_id = ((byte_value & 0xFF) << 16) | 0xC0000000;
        record->callback_id = group_bits | callback_id | (u16)record->callback_id;
        record++;
    } while (src[-1].flags != 0x80);
    return dst;
}
