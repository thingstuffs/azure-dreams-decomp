#include "common.h"
#include "town/player/record.h"
#include "town/scene/collision.h"
#include "town/person.h"
#include "town/player.h"


/* The selected contact is the word at +0x10 in the Town collision controller. */
s32 check_town_target_and_callback(const void *object) {
    s32 matches;

    matches = 0;
    if (town_actor_control.collider.head.selected == object) {
        matches = scene_object_payload_alias.action_callback == invoke_object_state_callback;
    }
    return matches;
}
