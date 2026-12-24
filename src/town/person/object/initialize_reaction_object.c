#include "common.h"
#include "town/person/state_updates.h"
#include "town/person/state_callbacks_api.h"
#include "shared/town_object.h"
#include "town/person/object.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "town/person/action_heading_tables.h"
#include "town/person/motion.h"

/* Initialize the object and set its handler. */
void initialize_reaction_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    initialize_object_entries(object, sprite, primary_reaction_entries);
    object->state_callback = advance_mother_event_bounded_motion;
}
