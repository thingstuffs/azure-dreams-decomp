#include "town/scene/state_data.h"
#include "shared/game_work.h"


/* Returns the 32-bit field at offset 0x10 in the selected 24-byte record. */
s32 get_selected_row_field_10(void)
{
    return scene_rows[selected_scene_row_index].unk_10;
}
