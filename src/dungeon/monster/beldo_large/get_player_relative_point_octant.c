#include "common.h"
#include "shared/entity_objects.h"
#include "dungeon/monster/beldo_large.h"



/* Return the direction from the global point to the target, or 9 if coincident. */
s32 get_player_relative_point_octant(ObjectPosition *target)
{

    if (view_reference_entity.x.w.i == target->x.w.i &&view_reference_entity.y.w.i == target->y.w.i) {
        return 9;
    }

    if (view_reference_entity.x.w.i < target->x.w.i) {
        if (view_reference_entity.y.w.i < target->y.w.i) {
            return 1;
        }
        if (target->y.w.i < view_reference_entity.y.w.i) {
            return 7;
        }
        return 0;
    }

    if (target->x.w.i < view_reference_entity.x.w.i) {
        if (view_reference_entity.y.w.i < target->y.w.i) {
            return 3;
        }
        if (target->y.w.i < view_reference_entity.y.w.i) {
            return 5;
        }
        return 4;
    }

    if (view_reference_entity.y.w.i < target->y.w.i) {
        return 2;
    }
    if (target->y.w.i < view_reference_entity.y.w.i) {
        return 6;
    }
    return 0;
}
