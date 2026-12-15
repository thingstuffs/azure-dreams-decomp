#ifndef SHARED_SOUND_STREAM_RESOURCE_H
#define SHARED_SOUND_STREAM_RESOURCE_H

#include "common.h"

/* The packed resource header used by the resident and dungeon sound loaders. */
typedef struct SoundStreamResourceEntry {
    s32 field_0;
} SoundStreamResourceEntry;

extern SoundStreamResourceEntry *sound_stream_resource_entries[];
extern SoundStreamResourceEntry *sound_stream_buffer_entries[2];

#endif
