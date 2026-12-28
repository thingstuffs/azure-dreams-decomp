/* Advances actor activation states from proximity checks and plays activation sounds. */
#include "common.h"

#include "shared/entity_objects.h"
#include "slus.h"
#include "engine/script.h"
#include "town/minigame/state.h"
#include "town/person.h"

/* Returns whether the absolute signed distance exceeds the supplied limit. */
static __inline__ s16 distance_exceeds(s32 limit, s32 distance) {
    return limit < __builtin_abs(distance);
}

/* Advance the actor state on nearby activation or release, playing the activation sound. */
void advance_actor_state_nearby_activation(TownObjectRecord *actor, ObjectPosition *position, SpriteFrameState *unused_sprite) {
    switch (actor->phase) {
    case 0:
    case 2:
        if (distance_exceeds(0x3FFFFF, view_reference_entity.x.v - position->x.v) != 0 ||
            is_runtime_script_or_map_change_pending() == 0 || check_town_target_and_callback(actor) == 0) {
            return;
        }
        SD_Call(0x50B);
        actor->timer = 0x20;
        actor->phase++;
        break;
    case 1:
    case 3:
        if (is_runtime_script_or_map_change_pending() != 0 && check_town_target_and_callback(actor) != 0) {
            return;
        }
        actor->phase = (actor->phase + 1) & 3;
        break;
    }
}
