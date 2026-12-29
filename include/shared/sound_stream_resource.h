#ifndef SHARED_SOUND_STREAM_RESOURCE_H
#define SHARED_SOUND_STREAM_RESOURCE_H

#include "common.h"

/* The packed resource header used by the resident and dungeon sound loaders. */
typedef struct SoundStreamResourceEntry {
    s32 sectors_and_destination;
} SoundStreamResourceEntry;

extern SoundStreamResourceEntry *sound_stream_resource_entries[];
/* The resource pointer that each of the two buffer slots holds, copied from sound_stream_resource_entries and
 * indexed by sound_stream_buffer_index (0 or 1). The size of exactly 2 matters; a larger or unsized declaration does
 * not match. */
extern SoundStreamResourceEntry *sound_stream_buffer_entries[2];

extern s16 sound_stream_marker_index[6];

#endif
