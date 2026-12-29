#include "common.h"
#include "shared/entity.h"
#include "engine/effect.h"
#include "engine/entity.h"

/* Scales the current value between two bounds, capping the result at 20. */
s32 calc_gauge_fill(ActorRecord *actor)
{
    s32 threshold_or_progress;
    s32 upper;
    s32 span_or_fill;

    threshold_or_progress = lookup_level_experience_threshold(actor, -1);
    upper = lookup_level_experience_threshold(actor, 0);
    span_or_fill = upper - threshold_or_progress;
    threshold_or_progress = actor->creature.experience - threshold_or_progress;
    span_or_fill = (threshold_or_progress * 20) / span_or_fill;
    if (span_or_fill >= 21) {
        span_or_fill = 20;
    }
    return span_or_fill;
}
