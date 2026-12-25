#include "town/person.h"
#include "shared/direction.h"

/* Select the fixed entry list and install the callback's initial state. */
void init_person_heading_quarter_turn(TownObjectRecord *object, s32 unused, SpriteFrameState *sprite) {
    initialize_object_entries(object, sprite, moving_reaction_entries);
    object->handler = advance_weedy_reaction;
    object->heading = ANGLE_QUARTER_TURN;
}
