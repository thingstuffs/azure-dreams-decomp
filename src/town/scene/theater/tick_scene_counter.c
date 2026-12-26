#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/scene/state_data.h"
#include "shared/town_root.h"

/* Decrements the current entry's counter for 0x5C8, otherwise checks 0x11FC. */
s32 tick_scene_counter(void) {
    if (get_script_flag_mask(F_sbs11_pad37) != 0) {
        town_scene_root->event_data[town_scene_root->entry_index].status.countdown--;
        if (town_scene_root->event_data[town_scene_root->entry_index].status.countdown == 0) {
            clear_script_flag_bit(F_sbs11_pad37);
        }
        return 0;
    }
    return get_script_flag_mask(Fp_pool_open) != 0;
}
