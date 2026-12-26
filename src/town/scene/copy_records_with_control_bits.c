#include "common.h"
#include "town/scene/word_spans.h"
#include "shared/game_work.h"
#include "town/scene.h"

/* Copies records through the end marker, patches control fields, and returns the destination end. */
TownSpawnEntry *copy_records_with_control_bits(TownSpawnEntry *dst, TownSpawnEntry *src, s32 control_bits, s32 byte_value)
{
    u32 group_bits;
    u32 callback_id;

    do {
        copy_forward_word_span(dst, src, 5);
        if (control_bits != 0) {
            dst->creation_argument.value = (control_bits & OBJECT_SET_KEY_MASK) | 0xC0000010;
        }
        group_bits = ((control_bits >> 8) & 0x3F) << 24;
        callback_id = ((byte_value & 0xFF) << 16) | 0xC0000000;
        dst->callback_id = group_bits | callback_id | (u16)dst->callback_id;
        dst++;
        src++;
    } while (src[-1].flags != TOWN_SPAWN_LIST_END);
    return dst;
}
