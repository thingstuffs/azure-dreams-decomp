#include "town/devkit/list_methods_data.h"
#include "town/devkit/grid_list_data.h"
#include "common.h"
#include "town/devkit.h"
#include "town/data.h"
#include "town/scene.h"


/* Selects a record list and resolves its indices through the global lookup table. */
void grid_resolve_indexed_records(s32 list_index) {
    TownSceneListRow *row;

    if (devkit_grid_list_busy_flag != 0) {
        devkit_trace_methods->print(devkit_grid_assert_format, devkit_grid_assert_filename, 0x59);
        devkit_trace_methods->set_mode(1);
    }
    devkit_grid_list_busy_flag = 1;
    advance_table_index_by_eight_byte_stride();
    devkit_grid_list_owner_ptr[0]->rows = devkit_grid_scene_row_tables[list_index];
    for (row = devkit_grid_list_owner_ptr[0]->rows; row->tag != 0x80; row++) {
        row->key = devkit_grid_row_index_lookup[0][row->key];
    }
}
