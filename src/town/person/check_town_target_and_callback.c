#include "common.h"
#include "town/scene/collision.h"
#include "town/person.h"
#include "town/player.h"

extern s32 scene_object_payload_alias;

/* The selected contact is the word at +0x10 in the Town collision controller. */
s32 check_town_target_and_callback(const void *object) {
    s32 matches;

    matches = 0;
    if (town_actor_control.collider.head.selected == object) {
        matches = scene_object_payload_alias == (s32) &invoke_object_state_callback;
    }
    return matches;
}
