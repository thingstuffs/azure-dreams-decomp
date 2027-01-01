#include "common.h"
#include "shared/direction.h"
#include "shared/entity_objects.h"
#include "dungeon/monster/beldo_large.h"

/* Return the direction from the global point to the target, or 9 if coincident. */
s32 get_player_relative_point_octant(ObjectPosition *position) {

    if (view_reference_entity.x.w.i == position->x.w.i && view_reference_entity.y.w.i == position->y.w.i) {
        return MAP_DIR_COINCIDENT;
    }

    if (view_reference_entity.x.w.i < position->x.w.i) {
        if (view_reference_entity.y.w.i < position->y.w.i) {
            return MAP_DIR_POS_X_POS_Y;
        }
        if (position->y.w.i < view_reference_entity.y.w.i) {
            return MAP_DIR_POS_X_NEG_Y;
        }
        return MAP_DIR_POS_X;
    }

    if (position->x.w.i < view_reference_entity.x.w.i) {
        if (view_reference_entity.y.w.i < position->y.w.i) {
            return MAP_DIR_NEG_X_POS_Y;
        }
        if (position->y.w.i < view_reference_entity.y.w.i) {
            return MAP_DIR_NEG_X_NEG_Y;
        }
        return MAP_DIR_NEG_X;
    }

    if (view_reference_entity.y.w.i < position->y.w.i) {
        return MAP_DIR_POS_Y;
    }
    if (position->y.w.i < view_reference_entity.y.w.i) {
        return MAP_DIR_NEG_Y;
    }
    return 0;
}
