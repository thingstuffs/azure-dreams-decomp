#ifndef ENGINE_EFFECT_DATA_H
#define ENGINE_EFFECT_DATA_H

#include "common.h"

/* A matching tick advances the fade sequence. A zero tick ends the list. */
typedef struct CdCueVisualStep {
    s16 tick;
    u8 unk_02[0x0E];
} CdCueVisualStep;

extern CdCueVisualStep cd_cue_effect_visual_data;

#endif
