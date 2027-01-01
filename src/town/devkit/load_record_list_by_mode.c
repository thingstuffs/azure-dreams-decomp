#include "common.h"
#include "town/data.h"
#include "town/devkit.h"
#include "town/devkit/work_trace_data.h"
#include "town/scene.h"
#include "town/scene/list_setup.h"
#include "town/scene/list_setup_data.h"

/* Installs the scene list of the mode or index and replaces each row's key index by its key. */
void load_record_list_by_mode(s32 table_index, s32 mode) {
    TownSpawnEntry *row;

    if (mode_list_entered_flag != 0) {
        overlay_trace_methods->print(mode_list_assert_format, mode_list_assert_filename, 0xE1);
        overlay_trace_methods->set_mode(1);
    }
    mode_list_entered_flag = 1;
    scale_index_and_add_offset();
    if (mode == SCENE_LIST_OVERRIDE) {
        overlay_work_state.list_owner->rows = mode_two_scene_list_rows;
    } else {
        overlay_work_state.list_owner->rows = mode_list_scene_row_tables[table_index];
    }
    for (row = overlay_work_state.list_owner->rows; row->flags != TOWN_SPAWN_LIST_END; row++) {
        row->callback.word = overlay_work_state.row_key_lookup[row->callback.word];
    }
}
