#ifndef ENGINE_AUDIO_RAM_BLOCK_H
#define ENGINE_AUDIO_RAM_BLOCK_H

#include "common.h"

/* Sixteen SPU RAM reservations, sorted by byte address. The table has an
 * eight-byte stride; address zero marks the end of the occupied prefix. */
typedef struct SoundRamBlock {
    s32 address;
    s32 size;
} SoundRamBlock;

#define SOUND_RAM_BLOCK_COUNT 16
extern SoundRamBlock audio_ram_blocks[SOUND_RAM_BLOCK_COUNT];

/* Byte selecting the reserved-size entry. */
extern u8 sound_ram_reserve_mode[];

/* These byte addresses bound the region available to reserve_sound_ram_block. */
enum SoundRamBounds {
    SOUND_RAM_FIRST_ADDRESS = 0x1010, /* Start allocating samples at the first usable sound RAM address */
    /* Reject start addresses outside the unsigned range relative to the first usable byte */
    SOUND_RAM_MAX_START_OFFSET = 0x7EFEF,
    SOUND_RAM_LAST_ADDRESS = 0x7FFFF, /* Reject a block when address plus size exceeds the last sound RAM address */
    SOUND_RAM_BYTES = 0x80000, /* Subtract the reserved sound memory from total capacity before accepting a block */
};

#endif
