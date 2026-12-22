#include "common.h"
#include "shared/town_object.h"

#include "town/person/object_setup.h"
#include "town/person/state_updates.h"
#include "town/person.h"
#include "town/person/object.h"

/* Count down after an unhandled entity update and choose a direction when the timer expires. */
void wait_then_choose_direction(TownObjectRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite, s32 update_arg) {
    if (select_object_setup_path(entity, motion, sprite) == 0) {
        entity->timer--;
        if ((s16)entity->timer <= 0) {
            choose_random_movement_direction(entity, motion, sprite);
        }
    }
}
