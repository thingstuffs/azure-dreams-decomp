#include "common.h"
#include "town/scene/word_spans.h"
#include "shared/game_work.h"
#include "town/scene.h"

/* Copies records through the end marker, patches control fields, and returns the destination end. */
TownSpawnEntry *copy_records_with_control_bits(TownSpawnEntry *dst, TownSpawnEntry *src, s32 control_bits,
                                               s32 set_index) {
    u32 group_bits;
    u32 set_number_and_tag;

    do {
        copy_forward_word_span(dst, src, TOWN_SPAWN_WORDS);
        if (control_bits != 0) {
            dst->creation_argument.resource_key_or_address =
                (control_bits & OBJECT_SET_KEY_MASK) | SPAWN_WORD_KEY | 0x10;
        }
        group_bits = SPAWN_KEY_ENTRY((control_bits >> SPAWN_ENTRY_SOURCE_SHIFT) & SPAWN_ENTRY_INDEX_MASK);
        set_number_and_tag = SPAWN_KEY_NUMBER(set_index & SPAWN_SET_NUMBER_MASK);
        dst->callback.word = group_bits | set_number_and_tag | (u16)dst->callback.word;
        dst++;
        src++;
    } while (src[-1].flags != TOWN_SPAWN_LIST_END);
    return dst;
}
