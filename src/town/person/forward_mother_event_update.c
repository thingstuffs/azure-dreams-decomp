#include "common.h"
#include "town/person/object_setup.h"
#include "town/person.h"
#include "town/person/object.h"

/* Forward the object and parameters to reset_person_animation_and_script_handler. */
void forward_mother_event_update(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    reset_person_animation_and_script_handler(object, position, sprite);
}
