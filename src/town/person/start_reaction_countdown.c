#include "town/person.h"
#include "town/person/mother/mother_event_motion.h"
#include "town/person/object_setup.h"
#include "town/person/action_heading_tables.h"


void start_reaction_countdown(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, reaction_countdown_heading_entries);
    object->state_callback = restart_reaction_when_timer_ends;
    object->timer = 4;
}
