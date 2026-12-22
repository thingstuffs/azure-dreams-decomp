/* This function exists twice in the game. */
#include "town/scene/list_setup_data.h"
#include "common.h"
#include "town/scene.h"


/* Sets up town data and resolves record indices through the lookup table. */
void load_fixed_record_list(s32 unused_list_length, s32 unused_record_value) {
    TownSceneListRow *data;

    if (fixed_record_list_load_guard != 0) {
        fixed_record_list_assert_state_pointer[0]->print(fixed_record_list_assert_format, fixed_record_list_assert_filename, 0x4B);
        fixed_record_list_assert_state_pointer[0]->set_mode(1);
    }
    fixed_record_list_load_guard = 1;
    func_80000C8C();
    fixed_record_list_owner_pointer[0]->rows = fixed_record_list_rows;
    data = fixed_record_list_owner_pointer[0]->rows;
    for (; data->tag != 0x80; data++) {
        data->key = fixed_record_list_index_lookup_pointer[0][data->key];
    }
}
