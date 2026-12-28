#include "common.h"
#include "town/person/object_setup.h"
#include "town/person/object.h"

/* Forward the object and update arguments to reset_person_animation_and_script_handler. */
void forward_object_setup_arguments(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    reset_person_animation_and_script_handler(object, position, sprite);
}
