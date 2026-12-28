#include "shared/actor_status_ids.h"
#include "common.h"
#include "engine/entity.h"
#include "dungeon/monster/cyclone.h"


/* Clears anorexia effect slots when the status is present and returns one on success. */
s32 clear_anorexia_if_present(ActorRecord *actor) {
    if (get_entity_effect_value(&actor->creature, STATUS_ANOREXIA) != 0) {
        end_actor_status_effects(actor, STATUS_ANOREXIA);
        return 1;
    }
    return 0;
}
