#include "common.h"
#include "shared/town_object.h"
#include "town/person.h"

/* Clears the object's state_index. */
void clear_mother_event_record_field(TownObjectRecord *object, ObjectPosition *unused_position,
                                     SpriteFrameState *unused_sprite) {
    object->state_index = 0;
}
