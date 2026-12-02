#include "common.h"
struct TownPlayerRecord;
#include "town/player/object_initialization_g00546.h"
#include "m2c_compat.h"
#include "shared/position_views.h"
#include "town/player.h"

/* extern */

   /* arg0 in tick_countdown_and_initialize_target */


void initialize_target_and_handler_table(struct TownPlayerRecord *, ObjectPosition *);
/* Decrement the countdown and call initialize_target_and_handler_table when it reaches zero. */
void tick_countdown_and_initialize_target(TownPlayerRecord *state, ObjectPosition *position) {
    u16 remaining_ticks;

    remaining_ticks = state->timer - 1;
    state->timer = remaining_ticks;
    if ((remaining_ticks << 0x10) <= 0) {
        initialize_target_and_handler_table(state, position);
    }
}
