#include "common.h"
#include "sdk/libgte.h"
#include "town/map.h"
#include "shared/scratchpad.h"
#include "shared/vector.h"

typedef struct ScratchQuad {
    u8 pad00[0x6C];
    ScreenPoint16 corners[4];
    ScratchQuadTurnOutput turn;
} ScratchQuad;

/* Checks the quad's angular gaps against a half-turn limit. */
s32 check_scratch_quad_half_turn_gaps(ScratchQuad *scratch) {
    if (scratch->corners[0].vx == 0 && scratch->corners[0].vy == 0) {
        return 1;
    }
    /* BYTES: The zero test reads the corner as one packed coordinate word. */
    if (*(u32 *)&scratch->corners[3] == 0) {
        return 1;
    }

    scratch->turn.angles[0] = ratan2(scratch->corners[0].vy, scratch->corners[0].vx);
    scratch->turn.angles[3] = ratan2(scratch->corners[3].vy, scratch->corners[3].vx);
    scratch->turn.angles[3] -= scratch->turn.angles[0];
    scratch->turn.gaps[2] = (4096 - scratch->turn.angles[3]) & 0xFFF;
    if (scratch->turn.gaps[2] >= 2049) {
        return 0;
    }
    /* BYTES: The zero test reads the corner as one packed coordinate word. */
    if (*(u32 *)&scratch->corners[2] == 0) {
        return 1;
    }

    scratch->turn.angles[2] = ratan2(scratch->corners[2].vy, scratch->corners[2].vx);
    scratch->turn.angles[2] -= scratch->turn.angles[0];
    scratch->turn.gaps[1] = (scratch->turn.angles[3] - scratch->turn.angles[2]) & 0xFFF;
    if (scratch->turn.gaps[1] >= 2049) {
        return 0;
    }
    /* BYTES: The zero test reads the corner as one packed coordinate word. */
    if (*(u32 *)&scratch->corners[1] == 0) {
        return 1;
    }

    scratch->turn.angles[1] = ratan2(scratch->corners[1].vy, scratch->corners[1].vx);
    scratch->turn.angles[1] = (scratch->turn.angles[1] - scratch->turn.angles[0]) & 0xFFF;
    if (scratch->turn.angles[1] >= 2049) {
        return 0;
    }
    scratch->turn.gaps[0] = (scratch->turn.angles[2] - scratch->turn.angles[1]) & 0xFFF;
    return scratch->turn.gaps[0] < 2049;
}
