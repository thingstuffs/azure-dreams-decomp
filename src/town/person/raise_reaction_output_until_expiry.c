#include "town/person_callbacks_api.h"
#include "common.h"
#include "town/person.h"
#include "shared/direction.h"

/* Turns the person by half a direction step per update; at the end starts Nico's way off the screen and faces opposite
 * the original heading. */
void spin_actor_then_start_nico_reaction(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 output_value;

    object->timer--;
    if (object->timer <= 0) {
        start_nico_leaving_screen(object, position, sprite);
        output_value = object->origin_heading + ANGLE_HALF_TURN;
    } else {
        output_value = object->heading + ANGLE_STEP / 2;
    }
    object->heading = output_value;
}

