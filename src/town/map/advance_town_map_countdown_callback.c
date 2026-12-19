#include "common.h"
#include "town/map.h"
#include "town/map/body.h"
#include "dungeon/level/townmap.h"

/* Decrement the countdown and activate the next callback when it becomes negative. */
void advance_town_map_countdown_callback(TownMapBody *state, ObjectPosition *position, SpriteFrameState *sprite) {
    state->timer--;
    if (state->timer < 0) {
        TownMapUpdate next_callback = state->next_update;
        state->update = next_callback;
        next_callback(state, position, sprite);
    }
}
