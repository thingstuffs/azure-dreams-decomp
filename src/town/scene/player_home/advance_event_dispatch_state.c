#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene.h"



/* Increment the record counter if it is below two. */
void advance_event_dispatch_state(void) {
    u8 counter;

    counter = town_event_state->dispatchState;
    if (counter < HOME_DISPATCH_COMPLETE) {
        town_event_state->dispatchState = counter + 1;
    }
}
