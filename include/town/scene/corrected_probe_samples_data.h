#ifndef TOWN_SCENE_CORRECTED_PROBE_SAMPLES_DATA_H
#define TOWN_SCENE_CORRECTED_PROBE_SAMPLES_DATA_H

#include "common.h"

/* The surface probes add three signed coordinates and advance by four words. */
typedef struct TownProbeSample {
    s32 x;
    s32 y;
    s32 z;
    s32 pad;
} TownProbeSample;

typedef TownProbeSample SurfaceQueryOffset;

extern TownProbeSample *town_corrected_probe_samples;

extern void init_probe_sample_buffers(void);
#endif
