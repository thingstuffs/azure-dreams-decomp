#ifndef SLUS_GP_AF3_PAIR_H
#define SLUS_GP_AF3_PAIR_H

#include "common.h"
#include "slus/gpu_scratch_data.h"
#include "shared/sound_stream_resource.h"

/* S_8006E704: array of pointers to a small struct whose only field this
 * function touches is a packed 32-bit "color/mode" word at offset 0 (top 9
 * bits = category, low 23 bits = an id taken from the ADDRESS of one of two
 * marker tables D_801C4640 / D_801BEE40, mirroring the func_8003F6D4 pack
 * idiom: (cat<<23) | (id & 0x7FFFFF)). */
typedef SoundStreamResourceEntry S_8006E704;

/* A single byte, kept a plain scalar and not wrapped in a struct because the code only reads the byte itself. */
/* sound_stream_buffer_entries: a 2-entry array of pointers into the entries of sound_stream_resource_entries,
 * indexed by the current or toggled slot selector sound_stream_buffer_index (0 or 1). The size of exactly 2
 * matters; a larger or unsized declaration does not match. */
#include "slus/data.h"

extern void drain_audio_commands_and_service_channels(void);
extern void wait_until_sound_idle(void);

/* Selects a buffered entry, registering it with the slot marker and applying the requested mode. */

/* Array of 8-byte entries, indexed by state. */
typedef struct {
    void *field0; /* first sound-set CD descriptor */
    void *field4; /* companion sound-set CD descriptor */
} SoundSetResourceEntry;
extern SoundSetResourceEntry sound_set_resources[];


/* Register callbacks and complete a state transition, returning 1 if already current. */


#endif
