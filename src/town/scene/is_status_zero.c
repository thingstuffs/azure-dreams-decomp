#include "common.h"
#include "town/scene.h"
#include "town/player.h"

/* Returns 1 while no floor of the tower has been reached. */
s32 is_deepest_floor_zero(void) {
    return get_deepest_floor() == 0;
}
