#include "common.h"

#include "town/person/object/set_direction_animations.h"
#include "town/person/object.h"
#include "town/data.h"

/* Gives the person person_advance_state_entries as animations and goes to its next phase. */
void set_direction_animations_and_advance_phase(TownObjectRecord *object, ObjectPosition *unused_position,
                                                struct SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, person_advance_state_entries);
    object->phase += 1;
}
