#include "common.h"
#include "town/scene.h"
#include "town/map/variant_data.h"

/* Copies each spawn entry and marks the copy as packed. A source entry with `active` set has its routine called with the address of the
 * output slot, and the next entry is copied into the same slot. */
TownSpawnEntry *populate_and_dispatch_entry_records(TownSpawnEntry *dst, TownSpawnEntry *src, s32 object_set_flags,
                                                    s32 set_index) {
    s32 entry_index;
    u32 group_bits;
    u32 set_number_and_tag;
    u16 callback_index;

    entry_index = object_set_flags;
    entry_index >>= SPAWN_ENTRY_SOURCE_SHIFT;

    do {
        copy_words(dst, src, TOWN_SPAWN_WORDS);

        if (object_set_flags != 0) {
            /* The scene module keeps its talk script at offset 0x10. */
            dst->creation_argument.resource_key_or_address =
                (object_set_flags & OBJECT_SET_KEY_MASK) | SPAWN_WORD_KEY | 0x10;
        }

        group_bits = SPAWN_KEY_ENTRY(entry_index & SPAWN_ENTRY_INDEX_MASK);
        set_number_and_tag = SPAWN_KEY_NUMBER(set_index & SPAWN_SET_NUMBER_MASK);
        callback_index = dst->callback.word;
        dst->callback.word = group_bits | set_number_and_tag | callback_index;

        if (src->active != 0) {
            src->creation_argument.routine(dst);
        } else {
            dst++;
        }
        src++;
    } while (src[-1].flags != TOWN_SPAWN_LIST_END);
    return dst;
}
