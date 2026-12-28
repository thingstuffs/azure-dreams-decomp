#include "common.h"
#include "town/person/object_setup.h"
#include "town/person/state.h"
#include "town/person/object.h"

/* Forward the object and update arguments to reset_person_animation_and_script_handler. */
void forward_flag_state_update(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    reset_person_animation_and_script_handler(object, position, sprite);
}
