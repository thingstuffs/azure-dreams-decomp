#include "common.h"
#include "shared/vector.h"
#include "engine/window.h"
#include "town/map.h"
#include "town/map/position.h"
#include "town/player.h"


typedef struct {
    IntVector3 first;
    IntVector3 second;
} Pair;

typedef struct {
    s32 x;
    s32 y;
    s32 z;
    s32 unused_0C;
    s32 unused_10;
} Work;

extern Pair paired_radial_effect_spreads;

/* Process a position and its raised copy using a local vector pair. */
void spawn_paired_radial_effects(struct TownObjectRecord *unused_owner, ObjectPosition *position) {
    Pair pair;
    Work raised_pos;

    pair = paired_radial_effect_spreads;
    raised_pos.x = position->x.v;
    raised_pos.y = position->y.v;
    raised_pos.z = position->z.v + 0x100000;
    spawn_radial_effect_objects(position, &pair, (scale_random_by_limit(2) & 0xFFFF) + 2);
    spawn_radial_objects(&raised_pos, &pair, (scale_random_by_limit(2) & 0xFFFF) + 2);
}
