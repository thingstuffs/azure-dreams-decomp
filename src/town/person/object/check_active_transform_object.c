#include "common.h"
#include "town/scene/collision.h"
#include "town/person/object.h"
#include "town/player.h"

extern s32 scene_object_payload_alias;

/* True when the active object shares its 0x60 field with `other` and the global hook is the default. */
s32 check_active_transform_object(TownObjectRecord *other) {
    s32 result;

    if (town_actor_control.collider.head.selected != 0) {
        result = 0;
        if (*(s32 *)((u8 *)town_actor_control.collider.head.selected + 0x60) ==
            other->slot) {
            result = scene_object_payload_alias == (s32)&invoke_object_state_callback;
        }
        return result;
    }
    return 0;
}

