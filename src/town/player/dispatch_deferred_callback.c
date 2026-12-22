#include "common.h"
#include "engine/script.h"
#include "town/player.h"


/*
 * Invokes town_player_action_callback with the three supplied values only when
 * service_script_controller returns zero.
 */
void dispatch_deferred_callback(s32 callback_first_value, s32 callback_second_value, s32 callback_third_value, s32 unused_value) {
    if (service_script_controller() == 0) {
        void (*callback)() = town_player_action_callback;
                /* The callback is loaded into a local before the call, to match the original. */
        callback(callback_first_value, callback_second_value, callback_third_value);
    }
}
