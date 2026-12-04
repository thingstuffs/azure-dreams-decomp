#include "common.h"
#include "town/scene.h"
#include "town/player.h"

/* Returns whether get_town_state_count reports zero. */
s32 is_status_zero(void) {
    return get_town_state_count() == 0;
}
