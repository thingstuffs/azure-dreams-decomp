#ifndef ENGINE_AUDIO_STAGING_DESTINATIONS_DATA_H
#define ENGINE_AUDIO_STAGING_DESTINATIONS_DATA_H

#include "common.h"
#include "sdk/libsnd.h"

/* The last header starts at +0x4E40. The total buffer size is unknown. */
typedef struct AudioStagingPrefix {
    VabHdr sequence;
    u8 bytes_0020[12256];
    VabHdr common;
    u8 bytes_3020[4096];
    VabHdr scene;
    u8 bytes_4040[3584];
    VabHdr special;
} AudioStagingPrefix;

extern AudioStagingPrefix audio_staging_storage[];

/* Four staging-buffer pointers initialized by init_audio_staging_buffers. */
extern struct VabHdr *audio_staging_destinations[4];

extern s32 audio_staging_sizes[4];

#endif
