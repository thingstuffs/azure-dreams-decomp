#include "town/scene/indexed_values_data.h"
#include "town/scene/hospital_grid_responses.h"
#include "common.h"
#include "town/scene.h"
#include "town/player.h"


/* Return the indexed table value, using entry 40 for indices of 41 or greater. */
s32 get_value_for_capped_deepest_floor(void) {
    s32 index = get_deepest_floor();
    s32 *value_table = town_count_clamped_values;
    s32 *value_entry;

    if (index < 0x29) {
        value_entry = &value_table[index];
    } else {
        value_entry = &value_table[40];
    }
    return *value_entry;
}
