/* Relinked copy of town/func_808BB5EC (func_808BB5EC.c); retail differs only at relocation sites; the twin's jump loop is spelled as the indexed do-while of its sibling func_808816D8. */
#include "town/scene/list_setup_data.h"
#include "common.h"
#include "town/scene.h"

extern TownSceneListOwner *D_00000E5C[];

/* Sets up town data and resolves record indices through the lookup table. */
void load_fixed_record_list(s32 unused_list_length, s32 unused_record_value) {
    s32 limit;
    s32 sentinel;
    u8 *tags;
    s32 i;
    TownSceneListRow *data;

    if (fixed_record_list_load_guard != 0) {
        fixed_record_list_assert_state_pointer[0]->report(fixed_record_list_assert_format, fixed_record_list_assert_filename, 0x4B);
        fixed_record_list_assert_state_pointer[0]->request_exit(1);
    }
    fixed_record_list_load_guard = 1;
    func_80000C8C();
    D_00000E5C[0]->rows = fixed_record_list_rows;
    data = D_00000E5C[0]->rows;
    limit = 0x80;
    if (data->tag != limit) {
        sentinel = 0x80;
        tags = &data->tag;
        i = 0;
        do {
            TownSceneListRow *row = (TownSceneListRow *)(tags + i * sizeof(*row) - 1);
            row->key = fixed_record_list_index_lookup_pointer[0][row->key];
            i++;
        } while (tags[i * sizeof(*data)] != sentinel);
    }
}
