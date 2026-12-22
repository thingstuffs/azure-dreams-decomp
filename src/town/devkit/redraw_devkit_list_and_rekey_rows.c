/* This redraw code exists twice. The other copy sets devkit_entry_list_busy_flag, this one devkit_rekey_list_busy_flag. */
#include "common.h"
#include "town/devkit.h"
#include "town/devkit/list_methods_data.h"
#include "town/scene/list_setup.h"
#include "town/scene/flag_list.h"

/* Devkit list redraw: raise the busy flag, rebuild the list and re-key every row. */
void redraw_devkit_list_and_rekey_rows(s32 unused_list_length, s32 unused_row_value) {
    s32 sentinel;
    u8 *tags;
    s32 i;
    TownSceneListRow *row_base;

    if (devkit_rekey_list_busy_flag[0] != 0) {
        devkit_list_methods[0]->print(devkit_rekey_assert_format, devkit_rekey_assert_filename, 0x4B);
        devkit_list_methods[0]->set_mode(1);
    }
    /* BYTES: keep the literal address; naming it as devkit_rekey_list_busy_flag changes the compiled code. */
    *(s32 *)0x807007B0 = 1;
    shift_index_and_add_offset();
    devkit_rekey_list_owner_ptr[0]->rows = devkit_rekey_scene_list_rows;
    row_base = devkit_rekey_list_owner_ptr[0]->rows;
    if (row_base->tag != 0x80) {
        sentinel = 0x80;
        tags = &row_base->tag;
        i = 0;
        do {
            TownSceneListRow *row = (TownSceneListRow *)(tags + i * sizeof(*row) - 1);
            row->key = devkit_rekey_row_index_lookup[0][row->key];
            i++;
        } while (tags[i * sizeof(*row_base)] != sentinel);
    }
}
