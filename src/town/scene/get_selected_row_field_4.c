#include "common.h"
#include "town/scene/state_data.h"
#include "m2c_compat.h"
#include "town/scene.h"



/* Returns the field at offset 0x04 of the selected 0x18-byte table entry. */
s32 get_selected_row_field_4(void) {
    return scene_rows[selected_scene_row_index].unk_04;
}
