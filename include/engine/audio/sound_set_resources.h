#ifndef ENGINE_AUDIO_SOUND_SET_RESOURCES_H
#define ENGINE_AUDIO_SOUND_SET_RESOURCES_H

#include "common.h"
#include "slus/gpu_scratch_data.h"
#include "shared/sound_stream_resource.h"

#include "slus/data.h"

#include "engine/audio.h"
#include "engine/scene/command_words.h"

/* Each sound set has an eight-byte entry with two CD command pointers. The loader reads the second field first. */
typedef struct {
    CdReadCommand *second_cd_command;
    CdReadCommand *first_cd_command; /* read before the other */
} SoundSetResourceEntry;
extern SoundSetResourceEntry sound_set_resources[];



#endif
