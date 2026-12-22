#include "town/data.h"
#include "common.h"
#include "town/scene/state_data.h"
#include "town/scene.h"


/* Return the lookup value indexed by the selected entry's byte at 0x16. */
s32 get_row_lookup_value(void) {
    u8 lookup_index;

    lookup_index = scene_rows[selected_scene_row_index].lookup_index;
    return scene_row_lookup_values[lookup_index];
}
