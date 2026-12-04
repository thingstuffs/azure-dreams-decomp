#include "common.h"
#include "town/player.h"

/* Decrement the object countdown and call its handler when it becomes negative. */
void tick_player_countdown(TownPlayerRecord *object, struct ObjectPosition *position)
{
    u16 countdown;

    countdown = object->timer - 1;
    object->timer = countdown;
    if ((s16)countdown < 0) {
        initialize_player_data_reference(object, position);
    }
}
