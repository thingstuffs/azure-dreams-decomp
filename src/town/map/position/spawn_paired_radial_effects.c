#include "common.h"
#include "shared/vector.h"
#include "engine/window.h"
#include "town/map.h"
#include "town/map/position.h"
#include "town/player.h"
#include "town/player/effect.h"

extern RadialSpreadPair paired_radial_effect_spreads;

/* Process a position and its raised copy using a local vector pair. */
void spawn_paired_radial_effects(struct TownObjectRecord *unused_owner, ObjectPosition *position) {
    RadialSpreadPair pair;
    ObjectPosition raised_pos;

    pair = paired_radial_effect_spreads;
    raised_pos.x.v = position->x.v;
    raised_pos.y.v = position->y.v;
    raised_pos.z.v = position->z.v + 0x100000;
    spawn_radial_effect_objects(position, &pair.first, (scale_random_by_limit(2) & 0xFFFF) + 2);
    spawn_radial_objects(&raised_pos, &pair.first, (scale_random_by_limit(2) & 0xFFFF) + 2);
}
