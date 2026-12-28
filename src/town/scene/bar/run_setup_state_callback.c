#include "town/scene.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"


/* Set F_sbs32_pad34, reserve town stream 15 and return 0. */
s32 set_sbs32_pad34_and_reserve_sequence_0f(void) {
    set_script_flag_sbs32_pad34();
    town_scene_root->services->town_seq_reserve(0xF, 0x200);
    return 0;
}
