#include "common.h"

#include "engine/util.h"

#include "engine/audio/ram_block.h"

/* Sort up to 16 entries before the first zero key in ascending key order. */
void sort_sound_ram_blocks(void)
{
    SoundRamBlock saved_entry;
    s32 entry_count;
    s32 entry_index;
    s32 compare_index;
    SoundRamBlock *scan_entry;
    SoundRamBlock *entry;
    SoundRamBlock *entries;
    SoundRamBlock *compare_entry;
    SoundRamBlock *sort_entry;

    entry_count = 0;
    scan_entry = audio_ram_blocks;
    do {
        if (scan_entry->address != 0) {
            entry_count++;
            if (entry_count < 16) {
                scan_entry = scan_entry + 1;
                continue;
            }
        }
        break;
    } while (entry_count < 16);

    entry_index = 0;
    if (entry_count > 0) {
        entry = audio_ram_blocks;
        entries = entry;
        do {
            compare_index = entry_count - 1;
            if (entry_index < compare_index) {
                s32 swap;

                sort_entry = entry;
                for (; entry_index < compare_index; compare_index--) {
                    compare_entry = &entries[compare_index];
                    swap = sort_entry->address > compare_entry->address;
                    if (swap != 0) {
                        saved_entry.size = sort_entry->size;
                        saved_entry.address = sort_entry->address;
                        sort_entry->size = compare_entry->size;
                        sort_entry->address = compare_entry->address;
                        compare_entry->size = saved_entry.size;
                        compare_entry->address = saved_entry.address;
                    }
                }
            }
            entry_index++;
            entry = entry + 1;
        } while (entry_index < entry_count);
    }
}
