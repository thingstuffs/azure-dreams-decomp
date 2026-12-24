#include "town/person/motion.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/town_object.h"
#include "town/person.h"
#include "town/player.h"
#include "town/person/motion_callbacks_api.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "town/person/object_setup.h"
#include "town/person/airborne_heading_tables.h"
#include "town/data.h"


/*
 * Rises by the vertical velocity at +0x14 and adds 0x20000 to it each step; at the apex (velocity no
 * longer negative) selects the D_800D6290 entries and installs advance_object_position.
 */
void rise_until_apex_then_advance_position(TownObjectRecord *object, ObjectPosition *motion, SpriteFrameState *sprite) {
    motion->z.v += motion->velocity_z.v;
    add_vertical_gravity(motion);
    if (motion->velocity_z.v >= 0) {
        initialize_object_entries((object), sprite, person_apex_transition_entries);
        object->handler = &advance_object_position;
    }
}
