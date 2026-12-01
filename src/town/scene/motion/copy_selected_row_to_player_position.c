#include "common.h"
#include "town/scene/state_data.h"
#include "town/scene/motion.h"


extern struct { void *ptr; s32 pad[2]; } town_scene_root;

/* Copy the selected entry value to the current object's destination field. */
void copy_selected_row_to_player_position(void) {
    s32 *value_ptr = *(s32 **) ((u8 *) town_scene_root.ptr + 0x1C);
    *value_ptr = scene_rows[selected_scene_row_index].unk_14;
}
