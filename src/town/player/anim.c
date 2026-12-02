#include "common.h"
#include "m2c_compat.h"
#include "town/player.h"
#include "town/player/record.h"



/* Invoke the object's callback. */
void invoke_object_state_callback(TownPlayerRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    ((TownPlayerAction)object->sub_callback)(object, position, sprite);
}
