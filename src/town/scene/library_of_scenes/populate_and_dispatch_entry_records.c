#include "common.h"
#include "town/scene.h"
#include "town/map/variant_data.h"

/* Copies each spawn entry and marks the copy as packed. A source entry with `active` set has its routine called with the address of the
 * output slot, and the next entry is copied into the same slot. */
TownSpawnEntry *populate_and_dispatch_entry_records(TownSpawnEntry *records, TownSpawnEntry *entries, s32 flags, s32 tag)
{
    TownSpawnEntry *record;
    TownSpawnEntry *entry;
    s32 record_flags;
    u32 tag_bits;
    u32 flag_bits;
    s32 header_word;
    u32 packed_word;
    s32 half_bits;

    /* BYTES: the original reuses the header constant register for the copy destination. */
    unsigned long header_or_addr;

    record = records;
    entry = entries;
    record_flags = flags;
    half_bits = record_flags >> 8;
    packed_word = record_flags & OBJECT_SET_KEY_MASK;
    header_or_addr = SPAWN_WORD_KEY | 0x10;
    header_word = packed_word | header_or_addr;
    half_bits &= 0x3F;
    flag_bits = SPAWN_KEY_ENTRY(half_bits);
    tag &= 0xFF;
    tag_bits = tag << 16;
    header_or_addr = (unsigned long)record;
loop_0:
    copy_words((s32 *)header_or_addr, entry, 5);
    if (record_flags != 0) {
        record->creation_argument.value = header_word;
    }
    packed_word = tag_bits | SPAWN_WORD_KEY;
    packed_word |= flag_bits & ~packed_word;
    half_bits = (u16)record->callback.word;
    record->callback.word = packed_word | half_bits;
    if (entry->active != 0) {
        entry->creation_argument.routine(record);
    } else {
        record++;
    }
    entry++;
    header_or_addr = (unsigned long)record;
    if (entry[-1].flags != TOWN_SPAWN_LIST_END)
        goto loop_0;
    return record;
}
