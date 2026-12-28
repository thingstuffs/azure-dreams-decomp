#include "town/person.h"
#include "shared/direction.h"

/* Select the fixed entry list and install the callback's initial state. */
void start_weedy_exit_offscreen(TownObjectRecord *object, s32 unused, SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, moving_reaction_entries);
    object->handler = advance_weedy_reaction;
    object->heading = ANGLE_QUARTER_TURN;
}
