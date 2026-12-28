#ifndef SLUS_GP_AF3_PAIR_H
#define SLUS_GP_AF3_PAIR_H

#include "common.h"
#include "slus/gpu_scratch_data.h"
#include "shared/sound_stream_resource.h"

/* sound_stream_buffer_entries: a 2-entry array of pointers into the entries of sound_stream_resource_entries,
 * indexed by the current or toggled slot selector sound_stream_buffer_index (0 or 1). The size of exactly 2
 * matters; a larger or unsized declaration does not match. */
#include "slus/data.h"

#include "engine/audio.h"

/* Selects a buffered entry, registering it with the slot marker and applying the requested mode. */

/* Array of 8-byte entries, indexed by state. */
typedef struct {
    void *field0; /* first sound-set CD descriptor */
    void *field4; /* companion sound-set CD descriptor */
} SoundSetResourceEntry;
extern SoundSetResourceEntry sound_set_resources[];



#endif
