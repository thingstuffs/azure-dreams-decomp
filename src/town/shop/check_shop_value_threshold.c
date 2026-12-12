#include "common.h"
#include "town/shop.h"

#include "shared/record_ptrs.h"
#include "shared/town_root.h"

/* Invoke the callback with 1 and check whether the stored value is at least 728. */
s32 check_player_y_threshold(void) {
    town_scene_root->services->callback_258(1);
    return town_scene_root->position->y >= 0x2D8;
}
