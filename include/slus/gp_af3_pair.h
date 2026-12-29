#ifndef SLUS_GP_AF3_PAIR_H
#define SLUS_GP_AF3_PAIR_H

#include "common.h"
#include "slus/gpu_scratch_data.h"
#include "shared/sound_stream_resource.h"

#include "slus/data.h"

#include "engine/audio.h"
#include "engine/scene/command_words.h"

/* Array of 8-byte entries, indexed by state. */
typedef struct {
    CdReadCommand *second_cd_command;
    CdReadCommand *first_cd_command; /* read before the other */
} SoundSetResourceEntry;
extern SoundSetResourceEntry sound_set_resources[];



#endif
