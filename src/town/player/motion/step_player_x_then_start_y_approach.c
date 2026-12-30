#include "town/player/position_handlers.h"
#include "common.h"
#include "town/player.h"
#include "shared/sprite_frame_state.h"

/* Add 4 to the player's X each update until the timer goes negative, then start the approach with
 * init_approach_record. */
void step_player_x_then_start_y_approach(TownPlayerRecord *countdown_state, ObjectPosition *position,
                                         SpriteFrameState *sprite) {
    countdown_state->timer--;
    if (countdown_state->timer < 0) {
        init_approach_record(countdown_state, position, sprite);
        return;
    }
    position->x.w.i += 4;
}
