#include "common.h"
#include "town/player/record.h"
#include "town/scene/collision.h"
#include "town/person/object.h"
#include "town/player.h"

/* True when the selected object has the same slot as the given one and the action callback is
 * invoke_object_state_callback. */
s32 is_person_selected_for_player_action(TownObjectRecord *other) {
    s32 result;

    if (town_actor_control.collider.head.selected != NULL) {
        result = 0;
        if (((TownObjectRecord *)town_actor_control.collider.head.selected)->slot == other->slot) {
            result = town_player_record.action_callback == invoke_object_state_callback;
        }
        return result;
    }
    return 0;
}

