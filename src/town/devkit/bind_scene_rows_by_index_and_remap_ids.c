#include "town/devkit/list_methods_data.h"
#include "town/devkit/grid_list_data.h"
#include "common.h"
#include "town/devkit.h"
#include "town/data.h"
#include "town/scene.h"

/* Installs the spawn rows of the scene with this index and replaces their callback numbers through the lookup table,
 * up to the row with flags 0x80. */
void bind_scene_rows_by_index_and_remap_ids(s32 list_index, s32 unused_setup_argument) {
    TownSpawnEntry *row;

    if (devkit_grid_list_busy_flag != 0) {
        devkit_trace_methods->print(devkit_grid_assert_format, devkit_grid_assert_filename, 0x59);
        devkit_trace_methods->set_mode(1);
    }
    devkit_grid_list_busy_flag = 1;
    scale_index_and_add_offset();
    devkit_grid_list_owner_ptr[0]->rows = devkit_grid_scene_row_tables[list_index];
    for (row = devkit_grid_list_owner_ptr[0]->rows; row->flags != TOWN_SPAWN_LIST_END; row++) {
        row->callback.word = devkit_grid_row_index_lookup[0][row->callback.word];
    }
}
