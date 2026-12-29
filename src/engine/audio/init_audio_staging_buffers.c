#include "common.h"
#include "engine/audio.h"
#include "engine/audio/slots.h"
#include "engine/audio/staging_destinations_data.h"
#include "slus/data.h"
#include "engine/audio/data.h"
#include "engine/audio/ram_block.h"


/* Offsets from audio_staging_storage locate the headers in audio_staging_destinations. */
enum BankHeaderOffset {
    AUDIO_BANK_MUSIC_HEADER_OFFSET = 0, /* Use the start of the staging area for the sequence bank header */
    AUDIO_BANK_COMMON_HEADER_OFFSET = 0x3000, /* Locate the header for the common effects bank */
    AUDIO_BANK_SCENE_HEADER_OFFSET = 0x4020, /* Locate the header for the 0x600 effects bank */
    AUDIO_BANK_SPECIAL_HEADER_OFFSET = 0x4E40, /* Locate the header for the 0x700 effects bank */
};

/* audio_staging_spu_offsets gives each staged bank its start address in sound RAM. */
enum BankSpuBase {
    AUDIO_BANK_COMMON_SPU_BASE = 0x3B990, /* Start the samples in sound RAM for the common effects bank */
    AUDIO_BANK_SCENE_SPU_BASE = 0x576E0, /* Start the samples in sound RAM for the 0x600 effects bank */
    AUDIO_BANK_SPECIAL_SPU_BASE = 0x69020, /* Start the samples in sound RAM for the 0x700 effects bank */
};

/* audio_staging_sizes holds the byte allocation for each bank in sound RAM. */
enum BankSpuSize {
    AUDIO_BANK_SPECIAL_SPU_BYTES = 0xFA00, /* Record the sample size in bytes for the 0x700 effects bank */
    AUDIO_BANK_SCENE_SPU_BYTES = 0x11940, /* Record the sample size in bytes for the 0x600 effects bank */
    AUDIO_BANK_COMMON_SPU_BYTES = 0x1BD50, /* Record the sample size in bytes for the common effects bank */
    AUDIO_BANK_SEQUENCE_SPU_BYTES = 0x3A980, /* Record the sample size in bytes for the sequence bank */
};

/* Initializes staging-buffer destinations and their parallel offset and size tables. */
void init_audio_staging_buffers(void) {
    s32 first_size = AUDIO_BANK_SEQUENCE_SPU_BYTES, second_offset = AUDIO_BANK_COMMON_SPU_BASE, second_size =
        AUDIO_BANK_COMMON_SPU_BYTES;
    s32 third_offset = AUDIO_BANK_SCENE_SPU_BASE, third_size = AUDIO_BANK_SCENE_SPU_BYTES, fourth_offset =
        AUDIO_BANK_SPECIAL_SPU_BASE;

    audio_staging_destinations[AUDIO_BANK_SEQUENCE] = audio_staging_storage;
    audio_staging_destinations[AUDIO_BANK_COMMON] = audio_staging_storage + AUDIO_BANK_COMMON_HEADER_OFFSET;
    audio_staging_destinations[AUDIO_BANK_SCENE] = audio_staging_storage + AUDIO_BANK_SCENE_HEADER_OFFSET;
    audio_staging_destinations[AUDIO_BANK_SPECIAL] = audio_staging_storage + AUDIO_BANK_SPECIAL_HEADER_OFFSET;

    audio_staging_spu_offsets[AUDIO_BANK_SEQUENCE] = SOUND_RAM_FIRST_ADDRESS;
    audio_staging_spu_offsets[AUDIO_BANK_COMMON] = second_offset;
    audio_staging_spu_offsets[AUDIO_BANK_SCENE] = third_offset;
    audio_staging_spu_offsets[AUDIO_BANK_SPECIAL] = fourth_offset;

    audio_staging_sizes[AUDIO_BANK_SEQUENCE] = first_size;
    audio_staging_sizes[AUDIO_BANK_COMMON] = second_size;
    audio_staging_sizes[AUDIO_BANK_SCENE] = third_size;
    audio_staging_sizes[AUDIO_BANK_SPECIAL] = AUDIO_BANK_SPECIAL_SPU_BYTES;
}
