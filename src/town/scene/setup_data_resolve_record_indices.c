#include "town/scene/list_setup.h"
#include "common.h"
#include "town/scene.h"
#include "town/devkit/flag_test_imports.h"
#include "town/scene/list_setup_data.h"


/* Sets up town data and resolves record indices through the lookup table. */
void setup_data_and_resolve_record_indices(s32 unused_list_length, s32 unused_record_value) {
    TownSceneListRow *data;

    if (devkit_setup_list_entered_flag != 0) {
        devkit_low_runtime_methods[0]->print(devkit_setup_assert_format, devkit_setup_assert_filename, 0x4B);
        devkit_low_runtime_methods[0]->set_mode(1);
    }
    devkit_setup_list_entered_flag = 1;
    func_80000DC8();
    devkit_setup_list_owner_ptr[0]->rows = devkit_setup_scene_list_rows;
    data = devkit_setup_list_owner_ptr[0]->rows;
    for (; data->tag != 0x80; data++) {
        data->key = devkit_setup_row_index_lookup_pointer[0][data->key];
    }
}
