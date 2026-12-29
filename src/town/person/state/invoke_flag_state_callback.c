#include "common.h"
#include "town/person/state.h"


/* Call the entry for the current phase in person_flag_state_callbacks. */
void invoke_flag_state_callback(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    person_flag_state_callbacks[object->phase](object, position, sprite);
}
