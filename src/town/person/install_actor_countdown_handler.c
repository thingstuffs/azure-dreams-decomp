#include "common.h"
#include "shared/object_index_slots.h"
#include "town/person.h"



/* Clear the actor's motion ID and hand over to animate_scale_and_restore with its timer at 10. */
void start_actor_squash_animation(TownObjectRecord *actor) {
    object_index_slots[actor->slot].motion_id = 0;
    actor->handler = animate_scale_and_restore;
    actor->timer = 0xA;
}
