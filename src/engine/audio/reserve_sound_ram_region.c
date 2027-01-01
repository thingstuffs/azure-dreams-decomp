#include "common.h"
#include "engine/util.h"
#include "slus/data.h"
#include "engine/audio/ram_block.h"

/* Use 0x1010 for the first block. For a free entry in a nonempty table, store the end address and return the start.
 * Return -1 if the end reaches the limit, or 0x1010 if the table is full. */
s32 reserve_sound_ram_region(s32 size) {
    s32 offset = SOUND_RAM_FIRST_ADDRESS;
    SoundRamBlock *first_entry = &audio_ram_blocks[0];

    if (first_entry->address == 0) {
        u32 initial_end = offset + size;
        u32 alloc_limit = SOUND_RAM_BYTES - sound_ram_reserved_sizes[sound_ram_reserve_mode[0]];

        if (initial_end >= alloc_limit) {
            return -1;
        }
        first_entry->address = offset;
        first_entry->size = size;
    } else {
        s32 entry_index = 0;
        u32 memory_end = SOUND_RAM_BYTES;
        SoundRamBlock *entry = first_entry;
        u8 reserve_index = sound_ram_reserve_mode[0];
        u32 end_offset;

        for (; entry_index < SOUND_RAM_BLOCK_COUNT; entry_index++, entry++) {
            if (entry->size != 0) {
                continue;
            }
            offset = entry->address;
            end_offset = offset + size;
            if (end_offset < memory_end - sound_ram_reserved_sizes[reserve_index]) {
                entry->address = end_offset;
                entry->size = size;
                break;
            }
            return -1;
        }
    }

    sort_sound_ram_blocks();
    return offset;
}
