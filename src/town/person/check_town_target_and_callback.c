#include "common.h"
#include "town/player/record.h"
#include "town/scene/collision.h"
#include "town/person.h"
#include "town/player.h"


/* Return 1 if this is the player's selected object and the action callback is invoke_object_state_callback. */
s32 check_town_target_and_callback(const void *object) {
    s32 matches;

    matches = 0;
    if (town_actor_control.collider.head.selected == object) {
        matches = town_player_record.action_callback == invoke_object_state_callback;
    }
    return matches;
}
