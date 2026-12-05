#include "common.h"
#include "m2c_compat.h"
#include "town/person.h"



/* Invokes the owner's callback. */
void call_owner_callback(TownObjectRecord *owner, ObjectPosition *motion, SpriteFrameState *output) {
    TownIndexedHandler callback = owner->state_callback.as_pm;

    callback(owner, motion, output);
}
