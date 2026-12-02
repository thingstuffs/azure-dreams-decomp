#include "town/scene/list_setup.h"
#include "common.h"
#include "town/scene.h"

/* Devkit link-at-0 image C copy of the scene-step routine reset_cursor_and_redraw_list (src/town/devkit/reset_cursor_and_redraw_list.c);
 * the latched length (0xD9C) and the redraw argument (0xDA0) are separate words here. */
extern void func_800007F0(s32);

/* Devkit scene step: reset the cursor, rebuild the list, latch its length and redraw. */
s32 reset_scene_cursor_and_redraw_list(void) {
    s32 list_length;

    func_800007F0(0);
    pass_pair_table_values();
    list_length = select_first_unmet_table_entry();
    devkit_scene_list_cursor_index = list_length;
    load_fixed_record_list(list_length, D_00000DA0);
    return devkit_scene_list_cursor_index;
}
