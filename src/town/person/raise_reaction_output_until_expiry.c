#include "town/person_callbacks_api.h"
#include "common.h"
#include "town/person.h"
#include "shared/direction.h"

/* Raise output as the timer counts down, then set it to the base value plus 0x800. */
void raise_reaction_output_until_expiry(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 output_value;

    object->timer--;
    if (object->timer <= 0) {
        initialize_actor_primary_handler(object, position, sprite);
        output_value = object->origin_heading + ANGLE_HALF_TURN;
    } else {
        output_value = object->heading + ANGLE_STEP / 2;
    }
    object->heading = output_value;
}

