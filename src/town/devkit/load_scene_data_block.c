#include "common.h"
#include "town/devkit.h"
#include "town/devkit/flag_test_imports.h"
#include "town/data.h"

/* Reset the town display, pick the scene's data block and relocate its pointer table. */
void load_scene_data_block(s32 scene, s32 mode)
{
    s32 sentinel;
    TownSceneListRow *rows;
    s32 first;

    if (devkit_block_list_busy_flag != 0) {
        devkit_runtime_methods->print(devkit_block_assert_format, devkit_block_assert_filename, 0xE2);
        devkit_runtime_methods->set_mode(1);
    }

    devkit_block_list_busy_flag = 1;
    scale_stored_value_and_base();

    if (mode == 2) {
        D_807030AC[0]->rows = devkit_block_override_scene_rows;
    } else {
        D_807030AC[0]->rows = devkit_block_scene_row_tables[scene];
    }
    rows = D_807030AC[0]->rows;
    first = rows->tag;
    sentinel = 0x80;
    if (first != sentinel) {
        s32 terminator = 0x80;
        u8 *tag = &rows->tag;
loop_0:
        {
            TownSceneListRow *row = (TownSceneListRow *)(tag - 1);
            s32 index = row->key;
            s32 *table = devkit_block_row_index_lookup;
            row->key = table[index];
            tag += sizeof(*row);
        }
        if (*tag != terminator)
            goto loop_0;
    }
}
