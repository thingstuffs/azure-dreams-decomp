#include "town/player/position_handlers.h"
#include "common.h"
#include "town/player.h"
#include "shared/sprite_frame_state.h"


/* Decrement the countdown, invoking its handler when exhausted or advancing the cursor by four. */
void tick_countdown_or_advance_cursor(TownPlayerRecord *countdown_state, ObjectPosition *position, SpriteFrameState *sprite) {
    countdown_state->timer--;
    if ((s16)countdown_state->timer < 0) {
        init_approach_record(countdown_state, position, sprite);
        return;
    }
    position->x.w.i += 4;
}
