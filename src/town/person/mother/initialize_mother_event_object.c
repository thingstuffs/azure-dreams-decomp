#include "common.h"
#include "shared/town_object.h"
#include "town/person/object.h"
#include "town/data.h"

#include "town/person/object/set_direction_animations.h"
#include "town/person.h"

/* Load Mother's default animations, clear the event reset byte and heading, and schedule a return to normal setup
 * on the next handler call. A further place of this source does this for another person. */
void init_mother_event_object(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    set_direction_animations((object), sprite, mother_event_default_entries);
    mother_event_reset_byte = 0;
    object->handler = &forward_mother_event_update;
    object->heading = 0;
}
