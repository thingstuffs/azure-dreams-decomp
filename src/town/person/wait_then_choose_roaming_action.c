#include "common.h"
#include "shared/town_object.h"

#include "town/person/object_setup.h"
#include "town/person/state_updates.h"
#include "town/person.h"
#include "town/person/object.h"

/* Lets the person rest until the timer runs out, then chooses a direction to walk; a running script takes over
 * instead. */
void wait_then_choose_roaming_action(TownObjectRecord *entity, ObjectPosition *position, SpriteFrameState *sprite) {
    if (select_object_setup_path(entity, position, sprite) == 0) {
        entity->timer--;
        if (entity->timer <= 0) {
            choose_random_movement_direction(entity, position, sprite);
        }
    }
}
