#ifndef SLUS_AUDIO_VOICE_DATA_H
#define SLUS_AUDIO_VOICE_DATA_H

#include "common.h"
#include "sdk/libspu.h"

/* Resident SLUS voice counts, masks, and current SPU request. */
extern s32 audio_voice_count;
extern s32 audio_voice_masks[SPU_VOICE_COUNT];
extern SpuVoiceAttr audio_voice_request;

#endif
