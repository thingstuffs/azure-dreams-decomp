#ifndef TOWN_SCENE_MOTION_PROBE_SAMPLE_STORAGE_H
#define TOWN_SCENE_MOTION_PROBE_SAMPLE_STORAGE_H

#include "common.h"
#include "town/scene/secondary_probe_samples_data.h"
#include "town/scene/corrected_probe_samples_data.h"

extern TownProbeSample surface_probe_sample_offsets[4];
extern TownProbeSample town_corrected_probe_sample_offsets[4];
extern TownProbeSample town_upper_bound_probe_sample_offsets[4];
extern TownProbeSample town_primary_probe_sample_offsets[6];
extern TownProbeSample town_secondary_probe_sample_entries[6];

/* The adjustment slot points to signed words. The callers pass the sample count separately. */
extern s32 town_probe_adjustment_sample_offsets[];
extern TownProbeSample town_position_entry_sample_offsets[];

#endif
