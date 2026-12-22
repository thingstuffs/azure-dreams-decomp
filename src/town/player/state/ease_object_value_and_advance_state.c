#include "common.h"
#include "town/player/object.h"
#include "town/player/state.h"
#include "town/player/record.h"
#include "town/player/position_handlers.h"


/* Ease the object's value toward -0x800000 until the timer expires, then advance the state. */
void ease_object_value_and_advance_state(TownPlayerRecord *player, ObjectPosition *position) {
    s32 current_value;

    player->timer--;
    if ((s16)player->timer > 0) {
        current_value = position->z.v;
        current_value += ((s32)0xFF800000 - current_value) / 2;
        position->z.v = current_value;
        return;
    }

    position->z.v = (s32)0xFF800000;
    clear_object_velocity(position);
    player->timer = 10;
    player->sub_callback = advance_coordinates_toward_target;
}
