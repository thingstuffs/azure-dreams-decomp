#ifndef TOWN_SCENE_MOTION_PROBE_SAMPLE_STORAGE_H
#define TOWN_SCENE_MOTION_PROBE_SAMPLE_STORAGE_H

#include "common.h"
#include "town/scene/secondary_probe_samples_data.h"
#include "town/scene/corrected_probe_samples_data.h"

extern Vec4i surface_probe_sample_offsets[4];
extern Vec4i town_corrected_probe_sample_offsets[4];
extern TownProbeSample town_upper_bound_probe_sample_offsets[4];
extern TownProbeSample town_primary_probe_sample_offsets[6];
extern TownProbeSample town_secondary_probe_sample_entries[6];

#endif
