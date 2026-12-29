#include "common.h"
#include "shared/vector.h"
#include "engine/window.h"
#include "town/map.h"
#include "town/map/position.h"
#include "town/player.h"
#include "town/player/effect.h"

/* Spawns radial effects at the position and at a point 16 units below it. */
void spawn_paired_radial_effects(struct TownObjectRecord *unused_owner, ObjectPosition *position) {
    RadialSpreadPair pair = { { 32, 0, 0 }, { 0, 0, 0 } };
    ObjectPosition offset_position;

    offset_position.x.v = position->x.v;
    offset_position.y.v = position->y.v;
    offset_position.z.v = position->z.v + 0x100000;
    spawn_radial_effect_objects(position, &pair.spread, (scale_random_by_limit(2) & 0xFFFF) + 2);
    spawn_radial_objects(&offset_position, &pair.spread, (scale_random_by_limit(2) & 0xFFFF) + 2);
}
