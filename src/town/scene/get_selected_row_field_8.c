#include "common.h"
#include "town/scene/state_data.h"
#include "town/scene.h"



/* Returns unk8 from the currently selected town entry. */
s32 get_selected_row_field_8(void) {
    return scene_rows[selected_scene_row_index].unk_08;
}
