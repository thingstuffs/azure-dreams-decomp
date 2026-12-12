#ifndef TOWN_SCENE_SECONDARY_PROBE_SAMPLES_DATA_H
#define TOWN_SCENE_SECONDARY_PROBE_SAMPLES_DATA_H

#include "common.h"

#include "shared/vector.h"

/* Each offset table is walked at a 16-byte stride. */
typedef struct TownProbeSample {
    s32 x;
    s32 y;
    s32 z;
    s32 pad;
} TownProbeSample;

extern TownProbeSample *town_primary_probe_samples;
extern TownProbeSample *town_secondary_probe_samples;

s16 evaluate_summed_vector_minus_base(IntVector3 *position, TownProbeSample *offsets, s32 offset_index);
s16 find_minimum_sampled_position(IntVector3 *position, TownProbeSample *offsets, s32 count);

#endif
