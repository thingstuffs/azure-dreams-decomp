#include "common.h"
#include "m2c_compat.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/scene/corrected_probe_samples_data.h"
#include "town/scene/secondary_probe_samples_data.h"

extern Vec4i town_corrected_probe_sample_offsets[4];
extern TownProbeSample town_upper_bound_probe_sample_offsets[4];
extern TownProbeSample town_primary_probe_sample_offsets[6];
extern M2C_UNK town_probe_adjustment_sample_offsets;
extern TownProbeSample town_secondary_probe_sample_entries[6];
extern M2C_UNK town_position_entry_sample_offsets;
#include "town/player/position_upper_bound_g00540.h"

/* Initialize six global pointers to their corresponding storage blocks. */
void init_probe_sample_buffers(void) {
    town_corrected_probe_samples = town_corrected_probe_sample_offsets;
    town_upper_bound_probe_samples_pointer = town_upper_bound_probe_sample_offsets;
    town_primary_probe_samples = town_primary_probe_sample_offsets;
    town_probe_adjustment_samples = &town_probe_adjustment_sample_offsets;
    town_secondary_probe_samples = town_secondary_probe_sample_entries;
    town_position_entry_samples = &town_position_entry_sample_offsets;
}
