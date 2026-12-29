#include "common.h"
#include "town/person/object_setup.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "engine/window.h"
#include "town/person.h"
#include "shared/object_node.h"
#include "town/person/motion.h"

// Starts a reaction jump with the reaction frames and an upward speed of 10.
void initialize_reaction_movement(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, reaction_movement_heading_entries);
    object->state_callback = advance_reaction_rise;
    position->velocity_z.v = WORLD_UNITS(-10);
    object->work_90 = scale_random_by_limit(3) + 1;
}
