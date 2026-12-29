#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "town/shop/home_rank.h"


/* When get_player_homerank gives 1 and F_30kinko_talk is clear, sets that flag and returns 1; else returns 0. */
s32 trigger_kinko_30_talk(void) {
    if (town_scene_root->services->get_player_homerank(0) != HOME_RANK_EXPANDED) {
        return 0;
    }
    if (get_script_flag_mask(F_30kinko_talk) != 0) {
        return 0;
    }
    set_script_flag_bit(F_30kinko_talk);
    return 1;
}
