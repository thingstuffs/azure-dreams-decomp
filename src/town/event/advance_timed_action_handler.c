#include "common.h"
#include "town/player/record.h"
#include "town/event.h"
#include "town/player/state_update_g00548.h"


/* Decrement the countdown, then reset it and switch handlers when it expires. */
void advance_timed_action_handler(TownPlayerRecord *object) {
    u16 countdown;

    countdown = object->timer - 1;
    object->timer = countdown;
    if ((countdown << 0x10) <= 0) {
        object->timer = 3U;
        object->sub_callback = &advance_player_state_table;
    }
}
