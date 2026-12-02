#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "m2c_compat.h"
#include "town/scene.h"



void init_sbs48_scene_flags(void);                            /* extern */
extern M2C_UNK D_80017A7C;
#include "town/scene/apply_global_pointer_deltas_a_g01232.h"
extern M2C_UNK vivian_outing_default_script;


/* Run setup and install the global and context pointers. */
void init_scene_pointers(s32 setup_input, s32 setup_param) {
    init_sbs48_scene_flags();
    D_80017B90 = &D_80017A7C;
    town_scene_root->position->default_script = &vivian_outing_default_script;
}
