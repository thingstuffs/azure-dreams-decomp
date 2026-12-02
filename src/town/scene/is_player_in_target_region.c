#include "common.h"
#include "shared/town_pointees.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"




/* Invokes the object's callback with 1, then checks its position against the target region. */
s32 is_player_in_target_region(void) {
    TownPositionState *position;
    s32 x;
    s32 y;

    town_scene_root->services->callback_248(1);

    position = town_scene_root->position;
    x = position->x;
    y = position->y;
    if ((u32)(x - 0x341) < 0x5FU) {
        if (y < 0x3F0) {
            return 1;
        }
    }
    return 0;
}
