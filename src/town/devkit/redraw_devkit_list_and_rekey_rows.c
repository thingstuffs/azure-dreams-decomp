/* This redraw code exists twice. The other copy sets devkit_entry_list_busy_flag, this one devkit_rekey_list_busy_flag. */
#include "common.h"
#include "town/devkit.h"
#include "town/devkit/list_methods_data.h"
#include "town/scene/list_setup.h"
#include "town/scene/flag_list.h"

/* Devkit list redraw: raise the busy flag, rebuild the list and re-key every row. */
void redraw_devkit_list_and_rekey_rows(s32 unused_list_length, s32 unused_row_value) {
    TownSceneListRow *row;

    if (devkit_rekey_list_busy_flag != 0) {
        devkit_list_methods[0]->print(devkit_rekey_assert_format, devkit_rekey_assert_filename, 0x4B);
        devkit_list_methods[0]->set_mode(1);
    }
    devkit_rekey_list_busy_flag = 1;
    shift_index_and_add_offset();
    devkit_rekey_list_owner_ptr[0]->rows = devkit_rekey_scene_list_rows;
    for (row = devkit_rekey_list_owner_ptr[0]->rows; row->tag != 0x80; row++) {
        row->key = devkit_rekey_row_index_lookup[0][row->key];
    }
}
