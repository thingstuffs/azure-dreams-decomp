#include "town/devkit/list_methods_data.h"
#include "common.h"
#include "town/devkit.h"
#include "town/devkit/flag_test_imports.h"
#include "town/devkit/runtime_callback_owner_data.h"
#include "town/scene/list_setup.h"


extern u8 devkit_redraw_assert_filename[16];


/* Devkit list redraw: raise the busy flag, rebuild the list and re-key every row. */
void redraw_busy_entry_list(void) {
    u8 *row_cursor;
    u8 *row_base;

    if (devkit_entry_list_busy_flag[0] != 0) {
        devkit_runtime_callback_owner[0]->func68(devkit_redraw_assert_format, devkit_redraw_assert_filename, 0x4B);
        devkit_runtime_callback_owner[0]->func74(1);
    }
    /* BYTES: keep the literal address; naming it as devkit_entry_list_busy_flag changes the compiled code. */
    *(s32 *)0x80700740 = 1;
    scale_stored_value_and_base_alt();
    devkit_list_owner_ptr[0]->data = devkit_scene_list_rows;
    row_base = devkit_list_owner_ptr[0]->data;
    {
        s32 limit;
        s32 check;
        s32 sentinel;
        s32 i;
        TownSceneListRow *rec;
        check = row_base[1];
        limit = 0x80;
        if (check != limit) {
            sentinel = 0x80;
            rec = (TownSceneListRow *)(row_base + 1);
            i = 0;
            do {
                *(s32 *)((u8 *)&rec[i] + 0xB) = devkit_row_key_remap_table_ptr[0][*(s32 *)((u8 *)&rec[i] + 0xB)];
                i++;
            } while (rec[i].tag != sentinel);
        }
    }
}
