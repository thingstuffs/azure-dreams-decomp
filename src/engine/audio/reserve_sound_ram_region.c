#include "common.h"
#include "engine/util.h"
#include "slus/data.h"
#include "engine/audio/ram_block.h"

/* Use 0x1010 for the first block. For a free entry in a nonempty table, store the end address and return the start.
 * Return -1 if the end reaches the limit, or 0x1010 if the table is full. */
s32 reserve_sound_ram_region(s32 size) {
    u8 initial_reserve_index;
    s32 *initial_reserve_sizes;
    s32 memory_end;
    s32 offset;
    SoundRamBlock *first_entry;
    s32 initial_end;
    s32 *reserve_sizes;
    s32 alloc_limit;
    s32 end_offset;
    SoundRamBlock *entry;
    s32 reserved_size;
    s32 entry_index;
    u8 reserve_index;

    offset = SOUND_RAM_FIRST_ADDRESS;
    first_entry = &audio_ram_blocks[0];
    if (first_entry->address != 0) {
        goto loop_start;
    }
    initial_end = size + SOUND_RAM_FIRST_ADDRESS;
    initial_reserve_index = sound_ram_reserve_mode[0];
    initial_reserve_sizes = sound_ram_reserved_sizes;

    alloc_limit = SOUND_RAM_BYTES - initial_reserve_sizes[initial_reserve_index];
    if ((u32)initial_end >= (u32)alloc_limit) {
        return -1;
    }
    first_entry->address = offset;
    first_entry->size = size;
    goto tail;

found:
    entry->address = end_offset;
    entry->size = size;
    sort_sound_ram_blocks();
    return offset;

loop_start:
    entry_index = 0;
    memory_end = SOUND_RAM_BYTES;
    entry = first_entry;
    reserve_index = sound_ram_reserve_mode[0];
    for (; 16 > entry_index; entry_index++, entry++) {
        if (entry->size != 0) {
            continue;
        }
        reserved_size = (reserve_sizes = sound_ram_reserved_sizes)[reserve_index];
        offset = entry->address;
        end_offset = offset + size;
        if ((u32)end_offset >= (u32)(memory_end - reserved_size)) {
            return -1;
        }
        goto found;
    }

tail:
    sort_sound_ram_blocks();
    return offset;
}
