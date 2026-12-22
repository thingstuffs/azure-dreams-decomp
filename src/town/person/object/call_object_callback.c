#include "common.h"
#include "town/person/object.h"

/* Calls the object's callback. */
void call_object_callback(TownObjectRecord *object, ObjectPosition *context, SpriteFrameState *motion) {
    object->handler(object, context, motion);
}
