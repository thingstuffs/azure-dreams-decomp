#include "shared/town_person_ids.h"
#include "common.h"
#include "town/shop.h"

#include "shared/record_ptrs.h"
#include "shared/town_root.h"

/* Invoke the callback with 1 and check whether the stored value is at least 728. */
s32 check_player_y_threshold(void) {
    town_scene_root->services->anyone_now_pos_get(TOWN_PERSON_PLAYER);
    return town_scene_root->position->y >= 0x2D8;
}
