/* Relinked copy of town/func_808816D8 (func_808816D8.c); the busy-flag store names this copy's flag 0x807007B0 (twin 0x80700740), otherwise retail differs only at relocation sites. */
#include "common.h"
#include "town/devkit.h"
#include "town/devkit/list_methods_data.h"
#include "town/scene/list_setup.h"


extern void shift_index_and_add_offset(void);


/* Devkit list redraw: raise the busy flag, rebuild the list and re-key every row. */
void redraw_devkit_list_and_rekey_rows(s32 unused_list_length, s32 unused_row_value) {
    u8 *row_cursor;
    u8 *row_base;

    if (devkit_rekey_list_busy_flag[0] != 0) {
        devkit_list_methods[0]->func68(devkit_rekey_assert_format, devkit_rekey_assert_filename, 0x4B);
        devkit_list_methods[0]->func74(1);
    }
    /* BYTES: keep the literal address; naming it as devkit_rekey_list_busy_flag changes the compiled code. */
    *(s32 *)0x807007B0 = 1;
    shift_index_and_add_offset();
    devkit_rekey_list_owner_ptr[0]->data = devkit_rekey_scene_list_rows;
    row_base = devkit_rekey_list_owner_ptr[0]->data;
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
                *(s32 *)((u8 *)&rec[i] + 0xB) = devkit_rekey_row_index_lookup[0][*(s32 *)((u8 *)&rec[i] + 0xB)];
                i++;
            } while (rec[i].tag != sentinel);
        }
    }
}
