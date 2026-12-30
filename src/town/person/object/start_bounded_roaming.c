#include "common.h"
#include "town/person/state_updates.h"
#include "town/person/state_callbacks_api.h"
#include "shared/town_object.h"
#include "town/person/object.h"

#include "town/person/object/set_direction_animations.h"
#include "town/person/action_heading_tables.h"
#include "town/person/motion.h"

void start_bounded_roaming(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, primary_reaction_entries);
    object->state_callback = advance_bounded_roaming_motion;
}
