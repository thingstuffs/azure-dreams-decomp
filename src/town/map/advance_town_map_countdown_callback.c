#include "common.h"
#include "m2c_compat.h"
#include "town/map.h"
#include "town/map/body.h"

/* Decrement the countdown and activate the next callback when it becomes negative. */
void advance_town_map_countdown_callback(TownMapBody *state, ObjectPosition *position, SpriteFrameState *sprite) {
    TownMapUpdate next_callback;
    u16 countdown;

    countdown = state->timer - 1;
    state->timer = countdown;
    if ((s16) countdown < 0) {
        next_callback = state->next_update;
        state->update = next_callback;
        next_callback(state, position, sprite);
    }
}
