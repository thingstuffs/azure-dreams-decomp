#include "common.h"
#include "engine/audio/slots.h"
#include "engine/util.h"
#include "slus/data.h"
#include "engine/audio/ram_block.h"

/* Register or resize a memory block at the requested address. */
s32 reserve_sound_ram_block(u32 addr, s32 size) {
    SoundRamBlock *block;
    SoundRamBlock *next_block;
    s32 slot;
    s32 next_slot;
    s32 slot_count;
    u32 block_addr;
    s32 end_addr;
    u8 reserve_index;

    if (addr - SOUND_RAM_FIRST_ADDRESS > SOUND_RAM_MAX_START_OFFSET) {
        return -1;
    }
    if (addr + size > SOUND_RAM_LAST_ADDRESS) {
        return -1;
    }

    block = audio_ram_blocks;
    if (block->address == 0) {
        if (addr + size < SOUND_RAM_BYTES - sound_ram_reserved_sizes[sound_ram_reserve_mode[0]]) {
            block->address = addr;
            block->size = size;
            sort_sound_ram_blocks();
            return addr;
        }
        return -1;
    }

    reserve_index = sound_ram_reserve_mode[0];
    for (slot = 0; slot < SOUND_RAM_BLOCK_COUNT; slot++, block++) {
        if (slot == 0) {
            if (addr < audio_ram_blocks[0].address) {
                if (audio_ram_blocks[0].address < size + addr) {
                    return -1;
                }
                for (; slot < SOUND_RAM_BLOCK_COUNT; slot++) {
                    if (audio_ram_blocks[slot].size == 0) {
                        audio_ram_blocks[slot].address = addr;
                        audio_ram_blocks[slot].size = size;
                        break;
                    }
                }
                slot_count = SOUND_RAM_BLOCK_COUNT;
                if (slot == slot_count) {
                    return -1;
                }
                break;
            }
        } else if (addr < block->address) {
            continue;
        }

        block_addr = block->address;
        if (block_addr == addr) {
            block->address = addr;
            block->size = size;
            return addr;
        }

        next_slot = slot + 1;
        next_block = &audio_ram_blocks[next_slot];
        if (next_block->size == 0) {
            if (size + addr < SOUND_RAM_BYTES - sound_ram_reserved_sizes[reserve_index]) {
                next_block->address = addr;
                next_block->size = size;
                break;
            }
            return -1;
        }

        if (block_addr >= addr) {
            continue;
        }
        if (addr >= next_block->address) {
            continue;
        }
        if (addr < block_addr + block->size) {
            return -1;
        }
        end_addr = addr + size;
        if (next_block->address < end_addr) {
            return -1;
        }

        for (; slot < SOUND_RAM_BLOCK_COUNT; slot++) {
            if (audio_ram_blocks[slot].size == 0) {
                audio_ram_blocks[slot].address = addr;
                audio_ram_blocks[slot].size = size;
                break;
            }
        }
        slot_count = SOUND_RAM_BLOCK_COUNT;
        if (slot == slot_count) {
            return -1;
        }
        break;
    }

    sort_sound_ram_blocks();
    return addr;
}
