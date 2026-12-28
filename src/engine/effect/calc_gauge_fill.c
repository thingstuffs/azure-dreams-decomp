#include "common.h"
#include "shared/entity.h"
#include "engine/effect.h"
#include "engine/entity.h"

/* Scales the current value between two bounds, capping the result at 20. */
s32 calc_gauge_fill(ActorRecord *actor)
{
    s32 lower;
    s32 upper;
    s32 range;

    lower = lookup_level_experience_threshold(actor, -1);
    upper = lookup_level_experience_threshold(actor, 0);
    range = upper - lower;
    lower = actor->creature.experience - lower;
    range = (lower * 20) / range;
    if (range >= 21) {
        range = 20;
    }
    return range;
}
