#include "common.h"
#include "shared/entity.h"
#include "dungeon/item.h"
#include "dungeon/item/get_actor_height_difference_api.h"

/* Returns the first actor's ground_height minus the second's; z grows downwards, so a positive result means the first
 * stands lower. */
s16 get_actor_height_difference(ActorRecord *left_actor, ActorRecord *right_actor) {
    return left_actor->creature.ground_height - right_actor->creature.ground_height;
}
