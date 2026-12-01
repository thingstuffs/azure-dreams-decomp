#include "common.h"
#include "town/scene/state_data.h"
#include "town/scene.h"


/* Returns the word at offset 12 in the selected 24-byte table entry. */
s32 get_selected_row_field_12(void) {
    return scene_rows[selected_scene_row_index].unk_0C;
}
