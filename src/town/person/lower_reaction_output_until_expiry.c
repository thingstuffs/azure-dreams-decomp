#include "common.h"
#include "town/person.h"

#include "town/person/object_setup.h"
#include "town/person/object.h"
#include "shared/direction.h"

/* Decrement the timer and lower output until expiry restores the base value. */
void lower_reaction_output_until_expiry(TownObjectRecord *obj, ObjectPosition *position, SpriteFrameState *sprite) {
    obj->timer--;
    if (obj->timer <= 0) {
        apply_object_setup_and_update(obj, position, sprite);
        obj->heading = obj->origin_heading;
        return;
    }
    obj->heading -= ANGLE_QUARTER_TURN;
}
