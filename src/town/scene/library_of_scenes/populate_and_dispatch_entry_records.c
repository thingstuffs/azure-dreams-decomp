#include "common.h"
#include "town/scene.h"
#include "town/map/variant_data.h"

/* Copies each spawn entry and marks the copy as packed. A source entry with `active` set has its routine called with the address of the
 * output slot, and the next entry is copied into the same slot. */
TownSpawnEntry *populate_and_dispatch_entry_records(TownSpawnEntry *dst, TownSpawnEntry *src, s32 object_set_flags,
                                                    s32 set_index) {
    TownSpawnEntry *dst_entry;
    TownSpawnEntry *src_entry;
    s32 record_flags;
    u32 set_number_bits;
    u32 group_bits;
    s32 header_word;
    u32 resource_key;
    u32 callback_key;
    s32 half_bits;

    /* BYTES: the original reuses the header constant register for the copy destination. */
    unsigned long header_or_addr;

    dst_entry = dst;
    src_entry = src;
    record_flags = object_set_flags;
    half_bits = record_flags >> SPAWN_ENTRY_SOURCE_SHIFT;
    resource_key = record_flags & OBJECT_SET_KEY_MASK;
    header_or_addr = SPAWN_WORD_KEY | 0x10;
    header_word = resource_key | header_or_addr;
    half_bits &= SPAWN_ENTRY_INDEX_MASK;
    group_bits = SPAWN_KEY_ENTRY(half_bits);
    set_index &= SPAWN_SET_NUMBER_MASK;
    set_number_bits = set_index << 16;
    header_or_addr = (unsigned long)dst_entry;
loop_0:
    copy_words((s32 *)header_or_addr, src_entry, TOWN_SPAWN_WORDS);
    if (record_flags != 0) {
        dst_entry->creation_argument.value = header_word;
    }
    callback_key = set_number_bits | SPAWN_WORD_KEY;
    callback_key |= group_bits & ~callback_key;
    half_bits = (u16)dst_entry->callback.word;
    dst_entry->callback.word = callback_key | half_bits;
    if (src_entry->active != 0) {
        src_entry->creation_argument.routine(dst_entry);
    } else {
        dst_entry++;
    }
    src_entry++;
    header_or_addr = (unsigned long)dst_entry;
    if (src_entry[-1].flags != TOWN_SPAWN_LIST_END)
        goto loop_0;
    return dst_entry;
}
