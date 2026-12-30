#include "common.h"
#include "shared/town_object.h"
#include "town/person.h"
#include "town/data.h"
#include "town/person/mother/mother_event_motion.h"

#include "town/person/object/set_direction_animations.h"
#include "shared/direction.h"

/* Load Mother's event animations, turn to three quarter turns and have the heading restored after ten ticks. */
void init_mother_event_turn_countdown(TownObjectRecord *object, ObjectPosition *unused_position,
                                      SpriteFrameState *sprite) {
    set_direction_animations((object), sprite, mother_event_object_entries);
    mother_event_reset_byte = 0;
    object->handler = &restore_heading_when_timer_ends;
    object->timer = 10;
    object->heading = 3 * ANGLE_QUARTER_TURN;
}
