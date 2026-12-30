#include "common.h"
#include "shared/entity.h"
#include "town/person/motion_callbacks_api.h"
#include "shared/town_object.h"
#include "town/person/object.h"
#include "town/data.h"

#include "town/person/object/set_direction_animations.h"

/* Start the person's reaction: set its entries, clear person_slot_reset_byte, and let it jump up at first with 10
 * units per tick. */
void init_reaction_object_with_z_velocity(TownObjectRecord *object, ObjectPosition *position,
                                          SpriteFrameState *sprite) {
    set_direction_animations((object), sprite, person_reaction_object_entries);
    person_slot_reset_byte = 0;
    object->handler = rise_until_apex_then_advance_position;
    position->velocity_z.v = WORLD_UNITS(-10);
}
