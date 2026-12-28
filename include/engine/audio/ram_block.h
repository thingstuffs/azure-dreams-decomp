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

#endif
