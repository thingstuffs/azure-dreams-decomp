#include "common.h"
#include "town/devkit.h"
#include "town/devkit/flag_test_imports.h"
#include "town/data.h"
#include "town/scene.h"

/* Pick the scene's town spawn rows, or the override rows in mode 2, and translate their callback IDs in place. */
void load_scene_data_block(s32 scene, s32 mode) {
    TownSpawnEntry *row;

    if (devkit_block_list_busy_flag != 0) {
        devkit_runtime_methods->print(devkit_block_assert_format, devkit_block_assert_filename, 0xE2);
        devkit_runtime_methods->set_mode(1);
    }

    devkit_block_list_busy_flag = 1;
    scale_index_and_add_offset();

    if (mode == SCENE_LIST_OVERRIDE) {
        devkit_scene_overlay_work.list_owner->rows = devkit_block_override_scene_rows;
    } else {
        devkit_scene_overlay_work.list_owner->rows = devkit_block_scene_row_tables[scene];
    }
    for (row = devkit_scene_overlay_work.list_owner->rows; row->flags != TOWN_SPAWN_LIST_END; row++) {
        row->callback.word = devkit_scene_overlay_work.row_key_lookup[row->callback.word];
    }
}
