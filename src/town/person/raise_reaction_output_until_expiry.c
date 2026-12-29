#include "town/person_callbacks_api.h"
#include "common.h"
#include "town/person.h"
#include "shared/direction.h"

/* Turns the person by half a direction step per update; at the end starts Nico's way off the screen and faces opposite
 * the original heading. */
void spin_actor_then_start_nico_reaction(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 heading;

    object->timer--;
    if (object->timer <= 0) {
        start_nico_leaving_screen(object, position, sprite);
        heading = object->origin_heading + ANGLE_HALF_TURN;
    } else {
        heading = object->heading + ANGLE_STEP / 2;
    }
    object->heading = heading;
}

