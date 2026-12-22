#include "shared/actor_status_ids.h"
#include "common.h"
#include "engine/entity.h"
#include "dungeon/monster/cyclone.h"


/* Clears anorexia effect slots when the status is present and returns one on success. */
s32 clear_anorexia_if_present(ActorRecord *actor) {
    if ((s16)get_entity_effect_value(actor, STATUS_ANOREXIA) != 0) {
        clear_slots_of_type(actor, STATUS_ANOREXIA);
        return 1;
    }
    return 0;
}
