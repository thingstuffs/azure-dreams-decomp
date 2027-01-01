#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "town/player/state.h"

#include "shared/town_root.h"

/* Picks one of the set love flags of Selfi, Fur, Mia and Nico at random, sets a flag for the pick and returns its
 * index 0 to 3, or -1 if none is set. */
s32 pick_available_love_option(void) {
    s32 available[4];
    s32 count;
    s32 choice;

    count = 0;
    available[0] = 0;
    available[1] = 0;
    available[2] = 0;
    available[3] = 0;

    if (get_script_flag_mask(Ft_selfy_love) != 0) {
        count = 1;
        available[0] = 1;
    }
    if (get_script_flag_mask(Ft_far_love) != 0) {
        count += 1;
        available[1] = 1;
    }
    if (get_script_flag_mask(Ft_mia_love) != 0) {
        count += 1;
        available[2] = 1;
    }
    if (get_script_flag_mask(Ft_niko_love) != 0) {
        count += 1;
        available[3] = 1;
    }

    if (count != 0) {
        do {
            choice = town_scene_root->services->rand_sn(4);
        } while (available[choice] == 0);
        set_script_flag_bit(choice + F_sbs35_pad12);
    } else {
        choice = -1;
    }

    return choice;
}
