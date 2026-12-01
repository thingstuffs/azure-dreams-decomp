#include "common.h"
#include "shared/game_work.h"
#include "shared/vector.h"
#include "slus/data.h"
#include "shared/entity.h"

/* D_80083160: shared state table (own view). Only the flags halfword at
 * offset 0x4 is touched here (bit0/bit1 select add-vs-subtract direction
 * for the two axis offsets below). */
/* D_80083CA8: sibling struct of code2.c's func_800419EC (which documents
 * offset 0 = rate/quotient, offset 4 = accumulator, offset 6 = short
 * (aka D_80083CAE), offset 8 = countdown timer). apply_camera_shake reads the
 * offset-4 accumulator both as a full 32-bit int AND, via the same bytes,
 * as the offset-6 short -- modeled with a union so both views are legal. */
typedef struct {
    s32 field0;   /* offset 0x0 -- rate/quotient */
    Fixed1616 u;
    u16 field8;   /* offset 0x8 -- countdown timer */
} S_80041900_D80083CA8;

extern S_80041900_D80083CA8 timed_entity_motion_state;

/* Same address as D_80083CA8.u.h.field6 (0x80083CA8+6 == 0x80083CAE), but
 * retail refetches it via a fresh hi/lo instead of reusing the already
 * -materialized D_80083CA8 base register, so it must be its own symbol. */

/* While the shake countdown runs, push the camera matrix's translation up or down by half the shake
 * amplitude and sideways by a quarter (directions from the frame word's low bits), then tick the
 * countdown and decay the amplitude by the per-tick step initialize_timed_motion_step computed. */
void apply_camera_shake(MATRIX *matrix)
{
    GameWork *direction_state = &g_game_work;
    S_80041900_D80083CA8 *motion_state = &timed_entity_motion_state;

    if (motion_state->field8 != 0) {
        if (direction_state->frame_counter & 2) {
            matrix->t[1] += (s16)motion_state->u.unsigned_parts.integer >> 1;
        } else {
            matrix->t[1] -= (s16)motion_state->u.unsigned_parts.integer >> 1;
        }

        if (direction_state->frame_counter & 1) {
            matrix->t[0] += (s16)timed_entity_motion_delta_alias[0] >> 2;
        } else {
            matrix->t[0] -= (s16)timed_entity_motion_delta_alias[0] >> 2;
        }

        timed_entity_motion_state.field8 -= 1;
        if (timed_entity_motion_state.field8 == 0 ||
            (timed_entity_motion_state.u.v -= timed_entity_motion_state.field0, timed_entity_motion_state.u.v < 0)) {
            timed_entity_motion_state.u.v = 0;
        }
    }
}
