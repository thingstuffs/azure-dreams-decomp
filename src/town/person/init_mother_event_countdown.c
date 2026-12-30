#include "common.h"
#include "shared/town_object.h"

#include "town/person/object/object_entries_aliases.h"
#include "town/scene/event.h"
#include "town/data.h"
#include "town/person/object.h"

#include "town/person/action_heading_tables.h"
#include "town/person.h"
#include "shared/direction.h"

/*
 * Starts primary_reaction_entries, then sets the heading to a quarter turn and a timer of 10 and hands over to
 * restore_heading_when_timer_ends.
 */
void init_mother_event_countdown(TownObjectRecord *object, struct ObjectPosition *unused_position,
                                 SpriteFrameState *sprite) {
    set_direction_animations((object), sprite, primary_reaction_entries);
    reacting_person_motion_id = 0;
    object->handler = restore_heading_when_timer_ends;
    object->timer = 10;
    object->heading = ANGLE_QUARTER_TURN;
}
