#include "dungeon/system/quad_turn.h"
#include "dungeon/system.h"
#include "shared/direction.h"

/* Turn check for the corners of a quad.
 * Code of the town program. The copy in DUNGEON.BIN is what the build left in the last sectors of a part of that file:
 * no caller, table or load record of the dungeon was found that enters it (link/leftovers/README.md, "Old copies"). */


/* Checks angular gaps between four stored vectors, returning 0 for a gap over half a turn and 1 for a
   zero vector. */
s32 check_scratch_quad_half_turn_gaps(ScratchQuad *scratch) {
    if (scratch->corners[0].vx == 0 && scratch->corners[0].vy == 0) {
        return 1;
    }
    if (scratch->corners[3].vx == 0 && scratch->corners[3].vy == 0) {
        return 1;
    }

    scratch->turn.angles[0] = ratan2(scratch->corners[0].vy, scratch->corners[0].vx);
    scratch->turn.angles[3] = ratan2(scratch->corners[3].vy, scratch->corners[3].vx);
    scratch->turn.angles[3] -= scratch->turn.angles[0];
    scratch->turn.gaps[2] = (ANGLE_FULL_TURN - scratch->turn.angles[3]) & ANGLE_MASK;
    if (scratch->turn.gaps[2] > ANGLE_HALF_TURN) {
        return 0;
    }
    if (scratch->corners[2].vx == 0 && scratch->corners[2].vy == 0) {
        return 1;
    }

    scratch->turn.angles[2] = ratan2(scratch->corners[2].vy, scratch->corners[2].vx);
    scratch->turn.angles[2] -= scratch->turn.angles[0];
    scratch->turn.gaps[1] = (scratch->turn.angles[3] - scratch->turn.angles[2]) & ANGLE_MASK;
    if (scratch->turn.gaps[1] > ANGLE_HALF_TURN) {
        return 0;
    }
    if (scratch->corners[1].vx == 0 && scratch->corners[1].vy == 0) {
        return 1;
    }

    scratch->turn.angles[1] = ratan2(scratch->corners[1].vy, scratch->corners[1].vx);
    scratch->turn.angles[1] = (scratch->turn.angles[1] - scratch->turn.angles[0]) & ANGLE_MASK;
    if (scratch->turn.angles[1] > ANGLE_HALF_TURN) {
        return 0;
    }
    scratch->turn.gaps[0] = (scratch->turn.angles[2] - scratch->turn.angles[1]) & ANGLE_MASK;
    return scratch->turn.gaps[0] <= ANGLE_HALF_TURN;
}
