#include "common.h"
#include "town/scene/state_data.h"
#include "m2c_compat.h"
#include "town/scene.h"



/* Check whether the selected record has identifier 0x5C. */
s32 is_selected_row_id_5c(void) {
    return scene_rows[selected_scene_row_index].unk_14 == 0x5C;
}
