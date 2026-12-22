#include "common.h"
#include "shared/entity.h"
#include "dungeon/item.h"

/* Returns the signed difference between the records' 16-bit values at offset 0x88. */
s16 get_actor_height_difference(ActorRecord *left_actor, ActorRecord *right_actor) {
    return (s16) (left_actor->ground_height - right_actor->ground_height);
}
