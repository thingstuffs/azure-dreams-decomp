#include "common.h"
#include "town/scene/choice_data.h"
#include "town/scene.h"
#include "town/data.h"

/* Return the value in scene_choice_values for the current choice ID. */
s32 get_indexed_table_entry(void) {
    return scene_choice_values[scene_choice_index];
}
