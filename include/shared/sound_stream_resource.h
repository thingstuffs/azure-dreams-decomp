#ifndef SHARED_SOUND_STREAM_RESOURCE_H
#define SHARED_SOUND_STREAM_RESOURCE_H

#include "common.h"

/* The packed resource header used by the resident and dungeon sound loaders. */
typedef struct SoundStreamResourceEntry {
    s32 sectors_and_destination;
} SoundStreamResourceEntry;

extern SoundStreamResourceEntry *sound_stream_resource_entries[];
extern SoundStreamResourceEntry *sound_stream_buffer_entries[2];

extern s16 sound_stream_marker_index[6];

#endif
