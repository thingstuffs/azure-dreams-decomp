#include "common.h"
#include "town/player.h"

#include "town/scene/secondary_probe_samples_data.h"

/* Call evaluate_summed_vector_minus_base with the input, town_primary_probe_samples, and parameter. */
s16 evaluate_primary_probe_samples(IntVector3 *position, s32 index) {
    return evaluate_summed_vector_minus_base(position, town_primary_probe_samples, index);
}
