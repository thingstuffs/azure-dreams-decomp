#include "town/scene/indexed_values_data.h"
#include "town/scene/hospital_grid_responses.h"
#include "common.h"
#include "town/scene.h"
#include "town/player.h"


/* Look up the value for the deepest floor reached, using entry 40 for floor 41 and above. */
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
