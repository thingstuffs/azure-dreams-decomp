#include "shared/object_node.h"
#include "town/minigame.h"
#include "common.h"
#include "m2c_compat.h"

/* Allocate a type 2 object and set its sound callback and countdown. */
void create_timed_sound(s16 value) {
    ObjectNodeHeader *object;
    TimedSoundObject *sound;

    object = allocate_flagged_object_node(2);
    if (object != NULL) {
        object->update_callback = tick_timed_sound;
        sound = NODE_BODY(object);
        sound->timer = value;
    }
}
