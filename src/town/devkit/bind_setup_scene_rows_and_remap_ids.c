#include "town/scene/list_setup.h"
#include "common.h"
#include "town/scene.h"
#include "town/devkit/flag_test_imports.h"
#include "town/scene/list_setup_data.h"

/* The same steps as mark_devkit_list_busy_and_remap_callbacks, for the builds linked at address zero. It is a source of its own because the host's table
 * is one entry shorter there, so print and set_mode stand four bytes earlier. */
void bind_setup_scene_rows_and_remap_ids(s32 unused_cursor_index, s32 unused_record_value) {
    TownSpawnEntry *row;

    if (devkit_setup_list_entered_flag != 0) {
        devkit_low_runtime_methods[0]->print(devkit_setup_assert_format, devkit_setup_assert_filename, 0x4B);
        devkit_low_runtime_methods[0]->set_mode(1);
    }
    devkit_setup_list_entered_flag = 1;
    scale_index_and_add_offset();
    devkit_setup_list_owner_ptr[0]->rows = devkit_setup_scene_list_rows;
    row = devkit_setup_list_owner_ptr[0]->rows;
    for (; row->flags != TOWN_SPAWN_LIST_END; row++) {
        row->callback.word = devkit_setup_row_index_lookup_pointer[0][row->callback.word];
    }
}
