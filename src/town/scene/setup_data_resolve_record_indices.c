#include "town/scene/list_setup.h"
#include "common.h"
#include "town/scene.h"
#include "town/devkit/flag_test_imports.h"
#include "town/scene/list_setup_data.h"


/* Sets up town data and resolves record indices through the lookup table. */
void setup_data_and_resolve_record_indices(s32 unused_list_length, s32 unused_record_value) {
    s32 limit;
    s32 sentinel;
    u8 *tags;
    s32 i;
    TownSceneListRow *data;

    if (devkit_setup_list_entered_flag != 0) {
        D_00001040[0]->report(devkit_setup_assert_format, devkit_setup_assert_filename, 0x4B);
        D_00001040[0]->request_exit(1);
    }
    devkit_setup_list_entered_flag = 1;
    func_80000DC8();
    devkit_setup_list_owner_ptr[0]->rows = devkit_setup_scene_list_rows;
    data = devkit_setup_list_owner_ptr[0]->rows;
    limit = 0x80;
    if (data->tag != limit) {
        sentinel = 0x80;
        tags = &data->tag;
        i = 0;
        do {
            TownSceneListRow *row = (TownSceneListRow *)(tags + i * sizeof(*row) - 1);
            row->key = devkit_setup_row_index_lookup_pointer[0][row->key];
            i++;
        } while (tags[i * sizeof(*data)] != sentinel);
    }
}
