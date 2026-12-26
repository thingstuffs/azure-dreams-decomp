#include "town/devkit/list_methods_data.h"
#include "common.h"
#include "town/devkit.h"
#include "town/devkit/runtime_callback_owner_data.h"
#include "town/scene/list_setup.h"
#include "town/data.h"

/* Raise the busy flag, install the rows in the list and replace the key of every row by the one the lookup gives. */
void redraw_busy_entry_list(s32 unused_list_length, s32 unused_row_value) {
    TownSpawnEntry *row;

    if (devkit_entry_list_busy_flag != 0) {
        devkit_runtime_callback_owner[0]->print(devkit_redraw_assert_format, devkit_redraw_assert_filename, 0x4B);
        devkit_runtime_callback_owner[0]->set_mode(1);
    }
    devkit_entry_list_busy_flag = 1;
    scale_stored_value_and_base();
    devkit_list_owner_ptr[0]->rows = devkit_scene_list_rows;
    for (row = devkit_list_owner_ptr[0]->rows; row->flags != 0x80; row++) {
        row->callback_id = devkit_row_key_remap_table_ptr[0][row->callback_id];
    }
}
