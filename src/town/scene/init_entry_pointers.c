#include "town/scene/event_buffer_data.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "m2c_compat.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/scene/event.h"

extern M2C_UNK D_80019814;
extern M2C_UNK D_80019884;

/* Initializes data pointers and computes the selected eight-byte entry address. */
void init_entry_pointers(void) {
    clear_script_flag_sbs14_pad02();
    scene_current_cell_pointer = &D_80019814;
    D_80019AF8 = ((s32)town_scene_root->event_data)
    + (town_scene_root->entry_index * 8);
    town_scene_root->position->default_script = &D_80019884;
}
