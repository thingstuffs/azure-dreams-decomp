#include "common.h"
#include "shared/object_index_slots.h"
#include "shared/town_person_ids.h"
#include "shared/town_object.h"
#include "town/person/object.h"
#include "town/person/state.h"

#include "town/person/object/set_direction_animations.h"
#include "town/data.h"

/* Initialize the object, clear Nico's motion number, and set its callback. */
void init_reaction_and_clear_nico_motion(TownObjectRecord *object, ObjectPosition *unused_position,
                                         SpriteFrameState *sprite) {
    set_direction_animations((object), sprite, reaction_object_heading_entries);
    object_index_slots[TOWN_PERSON_NICO].motion_id = 0;
    object->handler = &start_reaction_approach;
}
