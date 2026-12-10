#include "common.h"
#include "engine/window.h"
#include "town/player.h"
#include "town/player/effect.h"
#include "town/player/effect/random_spawns.h"



/* Decrements an object's countdown and triggers a randomized update when it expires. */
void tick_random_radial_spawns(TownObjectRecord *object, s32 target)
{
    RadialSpreadPair update_data;
    u16 ticks_left;

    update_data = radial_spawn_spread_extents;
    ticks_left = object->timer - 1;
    object->timer = ticks_left;
    if ((ticks_left << 0x10) <= 0) {
        object->timer = (u16)(scale_random_by_limit(0xA) + 5);
        spawn_radial_objects(target, &update_data.first, (scale_random_by_limit(2) & 0xFFFF) + 1);
    }
}
