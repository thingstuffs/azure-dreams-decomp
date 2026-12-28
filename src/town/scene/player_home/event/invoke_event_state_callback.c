#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/event.h"

typedef void *(*TownCallback)(void);




/* Invoke one of two callbacks using the current state index and return the resource it returns. */
void *invoke_event_state_callback(struct SceneObjectSet *unused_0, s32 unused_1, s32 unused_2)
{
    TownCallback callbacks[2] = {
        advance_event_state_and_get_resource,
        reset_selection_mode_and_get_response,
    };

    return callbacks[town_event_state->dispatchState]();
}

/* The two callbacks are placed in a local array on each call, to match the original. */
