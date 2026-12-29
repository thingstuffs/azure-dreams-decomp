#include "common.h"
#include "shared/town_object.h"
#include "town/person/state.h"
#include "town/person.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "shared/object_node.h"
#include "town/person/action_heading_tables.h"
#include "town/data.h"


/* Initialize the actor, clear the motion number of the person, and set its handler and counter. */
void start_timed_actor_animation(TownObjectRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    set_direction_animations((actor), sprite, person_clear_shared_flag_entries);
    animated_person_motion_id = 0;
    actor->handler = &apply_setup_on_timeout_variant_1;
    actor->timer = 0x15;
}
