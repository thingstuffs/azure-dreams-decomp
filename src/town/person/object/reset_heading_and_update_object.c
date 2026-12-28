#include "common.h"


#include "town/person/object_setup.h"
#include "town/person/object.h"

// Initialize the object's state and delegate the remaining setup.
void reset_heading_and_update_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    object->collider.head.active = 0;
    object->state_callback = call_object_callback;
    object->heading = get_heading_from_face_or_player(object, position);
    reset_person_animation_and_script_handler(object, position, sprite);
}
