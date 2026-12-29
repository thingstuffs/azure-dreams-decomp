#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "town/scene/object.h"
#include "shared/town_root.h"
#include "town/shop/home_rank.h"


/* Returns 1 if at least two of the listed records have their script flag set and the player's home has rank 2. */
s32 check_two_or_more_home_records_and_rank_two(void) {
    if (count_listed_enabled_records() >= 2) {
        if ((town_scene_root->services->get_player_homerank(0)) == HOME_RANK_FULLY_EXPANDED)
            return 1;
    }
    return 0;
}
