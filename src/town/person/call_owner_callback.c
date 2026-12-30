#include "common.h"
#include "town/person.h"

/* Invokes the owner's callback. */
void call_owner_callback(TownObjectRecord *owner, ObjectPosition *position, SpriteFrameState *sprite) {
    TownIndexedHandler callback = owner->state_callback;

    callback(owner, position, sprite);
}
