#include "shared/town_person_ids.h"
#include "common.h"
#include "town/shop.h"

#include "shared/record_ptrs.h"
#include "shared/town_root.h"

/* Returns whether the player's Y in the town is at least 0x2D8. */
s32 check_player_y_threshold(void) {
    town_scene_root->services->anyone_now_pos_get(TOWN_PERSON_PLAYER);
    return town_scene_root->position->variables[TOWN_VAR_Y] >= 0x2D8;
}
