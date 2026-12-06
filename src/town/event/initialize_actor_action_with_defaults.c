#include "common.h"
#include "town/scene/list_setup.h"
#include "town/event/object_setup.h"
#include "town/event.h"
#include "town/event/state.h"


/* Initialize the actor's action with shared state data and common_object_bounds. */
void initialize_actor_action_with_defaults(TownObjectRecord *actor, ObjectPosition *action_id, struct SpriteFrameState *action_state, void *state_data) {
    select_object_state_by_mode(actor, action_id, action_state, state_data, state_data, &common_object_bounds);
}
