#ifndef TOWN_SCENE_SECONDARY_PROBE_SAMPLES_DATA_H
#define TOWN_SCENE_SECONDARY_PROBE_SAMPLES_DATA_H

#include "common.h"

#include "shared/vector.h"

#include "town/scene/corrected_probe_samples_data.h"

extern TownProbeSample *town_primary_probe_samples;
extern TownProbeSample *town_secondary_probe_samples;

s16 evaluate_summed_vector_minus_base(IntVector3 *position, TownProbeSample *offsets, s32 offset_index);
s16 find_minimum_sampled_position(IntVector3 *position, TownProbeSample *offsets, s32 count);

#endif
