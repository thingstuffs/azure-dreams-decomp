#include "common.h"
#include "town/person.h"
#include "shared/entity.h"
#include "town/person/motion.h"

/* Starts moving the person toward the player, with a timer of 13. */
void start_reaction_move_toward_target(TownObjectRecord *object) {
    object->handler = &move_reaction_toward_target;
    object->timer = 0xD;
}
