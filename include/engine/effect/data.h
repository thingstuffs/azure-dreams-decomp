#ifndef ENGINE_EFFECT_DATA_H
#define ENGINE_EFFECT_DATA_H

#include "common.h"

/* A matching tick starts the next fade. A zero tick ends the list. */
typedef struct CdCueVisualStep {
    s16 tick;
    /* PAD: Bytes 0x02-0x0F keep the step of the table. They are zero in all eight entries and nothing reads them. */
    u8 pad_02[0x0E];
} CdCueVisualStep;

extern const CdCueVisualStep cd_cue_effect_visual_data[8]; /* seven steps and the end */

#endif
