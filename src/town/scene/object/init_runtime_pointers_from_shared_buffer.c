#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "m2c_compat.h"
#include "town/scene/flags.h"
#include "town/scene/object.h"
#include "town/scene/hooks.h"

#include "town/data.h"
extern M2C_UNK rev_b_object_set_records;
extern M2C_UNK D_80016F88;
extern M2C_UNK D_8001700C;

/* Initialize shared state and attach its data pointers. */
void init_runtime_pointers_from_shared_buffer(void) {
    copy_flag_state_to_target(repeat_entry_source_flag_id, repeat_entry_flag_id);
    install_object_set_table();
    build_object_set_and_select_lists_rev_b(installed_object_sets, &rev_b_object_set_records, &D_80016F88);
    town_scene_root->unk_34 = &rev_b_keyed_entry_table;
    town_scene_root->unk_28 = &rev_b_object_set_records;
    town_scene_root->unk_2C = &D_8001700C;
}
