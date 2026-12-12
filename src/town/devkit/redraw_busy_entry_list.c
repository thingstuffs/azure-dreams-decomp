#include "town/devkit/list_methods_data.h"
#include "common.h"
#include "town/devkit.h"
#include "town/devkit/flag_test_imports.h"
#include "town/devkit/runtime_callback_owner_data.h"
#include "town/scene/list_setup.h"

extern u8 devkit_redraw_assert_filename[16];

/* Devkit list redraw: raise the busy flag, rebuild the list and re-key every row. */
void redraw_busy_entry_list(void) {
    TownSceneListRow *row_base;

    if (devkit_entry_list_busy_flag[0] != 0) {
        devkit_runtime_callback_owner[0]->func68(devkit_redraw_assert_format, devkit_redraw_assert_filename, 0x4B);
        devkit_runtime_callback_owner[0]->func74(1);
    }
    /* BYTES: keep the literal address; naming it as devkit_entry_list_busy_flag changes the compiled code. */
    *(s32 *)0x80700740 = 1;
    scale_stored_value_and_base_alt();
    devkit_list_owner_ptr[0]->rows = devkit_scene_list_rows;
    row_base = devkit_list_owner_ptr[0]->rows;
    {
        s32 limit;
        s32 check;
        s32 sentinel;
        u8 *tags;
        s32 i;
        check = row_base->tag;
        limit = 0x80;
        if (check != limit) {
            sentinel = 0x80;
            tags = &row_base->tag;
            i = 0;
            do {
                TownSceneListRow *row = (TownSceneListRow *)(tags + i * sizeof(*row) - 1);
                row->key = devkit_row_key_remap_table_ptr[0][row->key];
                i++;
            } while (tags[i * sizeof(*row_base)] != sentinel);
        }
    }
}
