#ifndef ENGINE_AUDIO_STAGING_DESTINATIONS_DATA_H
#define ENGINE_AUDIO_STAGING_DESTINATIONS_DATA_H

#include "common.h"

/* Four staging-buffer pointers initialized by init_audio_staging_buffers. */
extern void *audio_staging_destinations[4];

extern s32 audio_staging_sizes[4];

#endif
