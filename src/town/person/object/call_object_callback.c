#include "common.h"
#include "town/person/object.h"

/* Calls the object's callback. */
void call_object_callback(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    object->handler(object, position, sprite);
}
