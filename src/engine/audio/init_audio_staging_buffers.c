#include "common.h"
#include "engine/audio.h"
#include "engine/audio/slots.h"
#include "engine/audio/staging_destinations_data.h"
#include "slus/data.h"

extern s32 audio_staging_sizes[4];

/* Initializes staging-buffer destinations and their parallel offset and size tables. */
void init_audio_staging_buffers(void) {
    s32 first_size = 0x3A980, second_offset = 0x3B990, second_size = 0x1BD50;
    s32 third_offset = 0x576E0, third_size = 0x11940, fourth_offset = 0x69020;

    audio_staging_destinations[0] = audio_staging_storage;
    audio_staging_destinations[1] = audio_staging_storage + 0x3000;
    audio_staging_destinations[2] = audio_staging_storage + 0x4020;
    audio_staging_destinations[3] = audio_staging_storage + 0x4E40;

    audio_staging_spu_offsets[0] = 0x1010;
    audio_staging_spu_offsets[1] = second_offset;
    audio_staging_spu_offsets[2] = third_offset;
    audio_staging_spu_offsets[3] = fourth_offset;

    audio_staging_sizes[0] = first_size;
    audio_staging_sizes[1] = second_size;
    audio_staging_sizes[2] = third_size;
    audio_staging_sizes[3] = 0xFA00;
}
