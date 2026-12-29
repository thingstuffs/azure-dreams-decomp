#ifndef TOWN_SCENE_SECONDARY_PROBE_SAMPLES_DATA_H
#define TOWN_SCENE_SECONDARY_PROBE_SAMPLES_DATA_H

#include "common.h"

#include "shared/vector.h"

#include "town/scene/corrected_probe_samples_data.h"

extern TownProbeSample *town_primary_probe_samples;
extern TownProbeSample *town_secondary_probe_samples;

s16 find_smallest_surface_x_at_probe(IntVector3 *position, TownProbeSample *offsets, s32 offset_index);
s16 find_smallest_surface_y_over_probes(IntVector3 *position, TownProbeSample *offsets, s32 count);

#endif
