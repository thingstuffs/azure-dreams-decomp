#include "common.h"
#include "town/scene/list_setup.h"
#include "town/event/object_setup.h"
#include "town/event.h"
#include "town/event/state.h"

/* Initialize the actor's action with shared state data and common_object_bounds. */
void init_actor_action_with_defaults(TownObjectRecord *actor, ObjectPosition *position, struct SpriteFrameState *sprite,
                                     s32 *state_data) {
    select_object_state_by_mode(actor, position, sprite, state_data, state_data, &common_object_bounds);
}
