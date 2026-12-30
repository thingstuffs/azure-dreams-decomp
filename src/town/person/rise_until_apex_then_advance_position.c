#include "town/person/motion.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/town_object.h"
#include "town/person.h"
#include "town/player.h"
#include "town/person/motion_callbacks_api.h"

#include "town/person/object/set_direction_animations.h"
#include "town/person/object_setup.h"
#include "town/person/airborne_heading_tables.h"
#include "town/data.h"

/*
 * Rises by the vertical velocity as gravity slows it; at the apex selects person_apex_transition_entries and
 * fall_person_after_apex.
 */
void rise_until_apex_then_advance_position(TownObjectRecord *object, ObjectPosition *position,
                                           SpriteFrameState *sprite) {
    position->z.v += position->velocity_z.v;
    add_vertical_gravity(position);
    if (position->velocity_z.v >= 0) {
        set_direction_animations((object), sprite, person_apex_transition_entries);
        object->handler = &fall_person_after_apex;
    }
}
