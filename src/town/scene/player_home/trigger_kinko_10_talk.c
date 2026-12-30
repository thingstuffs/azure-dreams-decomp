#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "town/shop/home_rank.h"

/* When get_player_homerank gives 0 and F_10kinko_talk is clear, sets that flag and returns 1; else returns 0. */
s32 trigger_kinko_10_talk(void) {
    if (town_scene_root->services->get_player_homerank(0) == HOME_RANK_BASE) {
        if (get_script_flag_mask(F_10kinko_talk) == 0) {
            set_script_flag_bit(F_10kinko_talk);
            return 1;
        }
    }
    return 0;
}
