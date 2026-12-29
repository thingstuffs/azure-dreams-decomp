#include "town/person/jump_motion.h"
#include "town/person/state.h"


/* Call the entry for the current phase in person_state_callbacks. */
void invoke_state_indexed_callback(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    TownIndexedHandler *callbacks = person_state_callbacks;
    s32 state_index = object->phase;
    callbacks[state_index](object, position, sprite);
}
