#include "common.h"
#include "engine/window.h"
#include "town/player.h"
#include "town/player/effect.h"
#include "town/player/effect/random_spawns.h"


/* Decrements an object's countdown and triggers a randomized update when it expires. */
void tick_random_radial_spawns(TownObjectRecord *object, struct ObjectPosition *position)
{
    RadialSpreadPair update_data = { { 32, 32, 0 }, { 0, 0, 0 } };

    object->timer--;
    if (object->timer <= 0) {
        object->timer = scale_random_by_limit(0xA) + 5;
        spawn_radial_objects(position, &update_data.spread, (scale_random_by_limit(2) & 0xFFFF) + 1);
    }
}
