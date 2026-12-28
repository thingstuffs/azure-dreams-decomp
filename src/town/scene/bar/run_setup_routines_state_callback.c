#include "town/scene.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/resource.h"





/* Set F_sbs32_pad34, prepare Okami's cape event, reserve town stream 14 and return 0. */
s32 init_okami_cape_and_reserve_sequence_0e(void) {
    set_script_flag_sbs32_pad34();
    init_okami_give_cape_state();
    town_scene_root->services->town_seq_reserve(0xE, 0x200);
    return 0;
}
