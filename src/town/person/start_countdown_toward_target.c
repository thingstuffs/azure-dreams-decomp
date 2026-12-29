#include "town/person.h"

/* Load moving_reaction_entries and start a 16-tick return toward the original X and Y and Z zero. */
void start_countdown_toward_target(TownObjectRecord *object, s32 unused, SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, moving_reaction_entries);
    object->handler = tick_countdown_toward_target;
    object->timer = 0x10;
}
